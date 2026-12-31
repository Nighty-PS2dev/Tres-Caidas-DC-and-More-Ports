#!/usr/bin/env python3
"""Comparative, explicitly emulated performance probe for V2 and V3.

This is a diagnostic harness, not a hardware benchmark. It measures startup to
window.G, navigation latency to two animation frames, and requestAnimationFrame
intervals. GPU memory is reported only when the browser exposes it.
"""
from __future__ import annotations

import argparse
import json
import statistics
import time
from pathlib import Path

from playwright.sync_api import sync_playwright


def percentile(values: list[float], fraction: float) -> float:
    if not values:
        return 0.0
    ordered = sorted(values)
    position = (len(ordered) - 1) * fraction
    lower = int(position)
    upper = min(lower + 1, len(ordered) - 1)
    weight = position - lower
    return ordered[lower] * (1 - weight) + ordered[upper] * weight


def summary(values: list[float]) -> dict[str, float | int]:
    if not values:
        return {"samples": 0}
    return {
        "samples": len(values),
        "mean": round(statistics.mean(values), 3),
        "p50": round(percentile(values, 0.50), 3),
        "p95": round(percentile(values, 0.95), 3),
        "p99": round(percentile(values, 0.99), 3),
        "min": round(min(values), 3),
        "max": round(max(values), 3),
    }


def metric_map(metrics: list[dict]) -> dict[str, float]:
    return {item["name"]: float(item["value"]) for item in metrics}


def measure_one(browser, label: str, url: str, run: int, viewport: dict, frame_count: int) -> dict:
    context = browser.new_context(viewport=viewport, reduced_motion="reduce")
    page = context.new_page()
    errors: list[str] = []
    failed: list[str] = []
    response_bytes: list[int] = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.on("requestfailed", lambda request: failed.append(request.url))
    page.on("response", lambda response: response_bytes.append(int(response.headers.get("content-length", "0") or 0)))
    cdp = context.new_cdp_session(page)
    cdp.send("Network.enable")
    cdp.send("Network.setCacheDisabled", {"cacheDisabled": True})
    cdp.send("Performance.enable")

    started = time.perf_counter()
    page.goto(url, wait_until="domcontentloaded", timeout=90000)
    page.wait_for_function("window.G", timeout=90000)
    startup_ms = (time.perf_counter() - started) * 1000

    # Two frames include style/layout and the next rendered frame, rather than
    # treating a synchronous DOM assignment as a completed visual update.
    ui_samples = page.evaluate("""async () => {
      const tabs = ['lobby', 'ropero', 'tienda', 'pase', 'ajustes', 'lobby'];
      const samples = [];
      for (const tab of tabs) {
        const start = performance.now();
        G.setTab(tab);
        await new Promise(requestAnimationFrame);
        await new Promise(requestAnimationFrame);
        samples.push(performance.now() - start);
      }
      return samples;
    }""")
    frame_samples = page.evaluate("""async count => {
      const samples = [];
      let previous = performance.now();
      for (let index = 0; index < count; index++) {
        await new Promise(requestAnimationFrame);
        const now = performance.now();
        samples.push(now - previous);
        previous = now;
      }
      return samples;
    }""", frame_count)
    metrics = metric_map(cdp.send("Performance.getMetrics")["metrics"])
    memory = page.evaluate("""() => performance.memory ? {
      usedJSHeapSize: performance.memory.usedJSHeapSize,
      totalJSHeapSize: performance.memory.totalJSHeapSize,
      jsHeapSizeLimit: performance.memory.jsHeapSizeLimit
    } : null""")
    gpu = page.evaluate("""() => {
      const canvas = document.querySelector('#c');
      const gl = canvas && (canvas.getContext('webgl2') || canvas.getContext('webgl'));
      if (!gl) return {renderer: null, vendor: null};
      const extension = gl.getExtension('WEBGL_debug_renderer_info');
      return extension ? {
        vendor: gl.getParameter(extension.UNMASKED_VENDOR_WEBGL),
        renderer: gl.getParameter(extension.UNMASKED_RENDERER_WEBGL)
      } : {vendor: null, renderer: null};
    }""")
    row = {
        "run": run,
        "version": label,
        "url": url,
        "startupMs": round(startup_ms, 3),
        "requests": len(response_bytes),
        "responseBytes": sum(response_bytes),
        "uiLatencyMs": ui_samples,
        "frameMs": frame_samples,
        "cdpMetrics": metrics,
        "performanceMemory": memory,
        "gpu": gpu,
        "gpuMemoryBytes": None,
        "gpuMemoryNote": "Not exposed by this Chromium/WebGL diagnostic path",
        "errors": errors,
        "failedRequests": failed,
    }
    context.close()
    return row


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--v2-url", default="http://127.0.0.1:8000/tres-caidas.html#dev")
    parser.add_argument("--phase1-url", help="URL of the Git-preserved phase-1 entrypoint")
    parser.add_argument("--phase2-url", default="http://127.0.0.1:8000/index.html#dev")
    parser.add_argument("--runs", type=int, default=2)
    parser.add_argument("--frames", type=int, default=45)
    parser.add_argument("--viewport", default="1200x700")
    parser.add_argument("--output", default="/tmp/v3-performance-compare.json")
    args = parser.parse_args()
    width, height = (int(value) for value in args.viewport.lower().split("x", 1))
    viewport = {"width": width, "height": height}
    urls = {"v2": args.v2_url, "phase2": args.phase2_url}
    if args.phase1_url:
        urls["phase1"] = args.phase1_url
    labels = list(urls)
    rows: list[dict] = []

    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(headless=True, args=[
            "--no-sandbox", "--disable-dev-shm-usage", "--use-gl=angle",
            "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist",
        ])
        try:
            for run in range(1, args.runs + 1):
                # Rotate the order so a slow first run does not always favor one version.
                offset = (run - 1) % len(labels)
                order = labels[offset:] + labels[:offset]
                for label in order:
                    row = measure_one(browser, label, urls[label], run, viewport, args.frames)
                    rows.append(row)
                    print(json.dumps({
                        "version": label, "run": run,
                        "startupMs": row["startupMs"],
                        "responseBytes": row["responseBytes"],
                        "errors": row["errors"], "failedRequests": row["failedRequests"],
                    }), flush=True)
        finally:
            browser.close()

    versions = {}
    for label in labels:
        selected = [row for row in rows if row["version"] == label]
        ui = [value for row in selected for value in row["uiLatencyMs"]]
        frames = [value for row in selected for value in row["frameMs"]]
        heap = [row["cdpMetrics"]["JSHeapUsedSize"] for row in selected if "JSHeapUsedSize" in row["cdpMetrics"]]
        versions[label] = {
            "runs": len(selected),
            "startupMs": summary([row["startupMs"] for row in selected]),
            "uiLatencyMs": summary(ui),
            "frameMs": summary(frames),
            "fpsFromMeanFrame": round(1000 / statistics.mean(frames), 3) if frames else None,
            "jsHeapUsedBytes": summary(heap),
            "responseBytes": [row["responseBytes"] for row in selected],
            "requests": [row["requests"] for row in selected],
            "errors": [error for row in selected for error in row["errors"]],
            "failedRequests": [url for row in selected for url in row["failedRequests"]],
        }
    output = {
        "environment": {
            "kind": "emulated",
            "browser": f"Chromium {browser.version}",
            "renderer": "SwiftShader (software), not physical GPU hardware",
            "viewport": args.viewport,
            "reducedMotion": True,
            "cacheDisabled": True,
        },
        "method": {
            "startup": "goto to window.G; not a visual-readiness measurement",
            "uiLatency": "G.setTab to two requestAnimationFrame callbacks",
            "frames": "requestAnimationFrame intervals; P50/P95/P99 in milliseconds",
            "memory": "CDP Performance.getMetrics JSHeapUsedSize; GPU memory not exposed",
        },
        "versions": versions,
        "results": rows,
    }
    Path(args.output).write_text(json.dumps(output, indent=2))
    print(json.dumps({"ok": not any(v["errors"] or v["failedRequests"] for v in versions.values()), "output": args.output, "versions": versions}, indent=2), flush=True)
    return 0 if all(not v["errors"] and not v["failedRequests"] for v in versions.values()) else 1


if __name__ == "__main__":
    raise SystemExit(main())
