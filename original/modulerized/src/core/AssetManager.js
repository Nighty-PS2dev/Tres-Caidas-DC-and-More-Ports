/**
 * Central image resource registry for Tres Caídas V3.
 *
 * The manifest contains URLs and immutable metadata, never base64 payloads.
 * Records are shared by key, decoded once, and can be retained/released or
 * explicitly pruned by future modular systems. The legacy adapter uses
 * getAtlasRecord(); it does not implicitly destroy images still in use.
 */
export class AssetManager {
  constructor(manifest, baseUrl) {
    if (!manifest?.sections) throw new TypeError("A valid art manifest is required");
    this.manifest = manifest;
    this.baseUrl = baseUrl;
    this.art = { m: {}, b: {}, c: {}, s: {} };
    this.entries = new Map();
    this.records = new Map();
    this.aliases = new Map();
    this.urls = new Set();

    for (const [section, values] of Object.entries(manifest.sections)) {
      this.art[section] ??= {};
      for (const [key, entry] of Object.entries(values)) {
        const id = `${section}:${key}`;
        const url = new URL(entry.path, baseUrl).href;
        const record = { ...entry, id, section, key, url };
        this.entries.set(id, record);
        this.art[section][key] = url;
        this.urls.add(url);
        this.aliases.set(id, id);
        // A direct key is only an alias when it is unambiguous. Atlas lookups
        // always use the explicit s:<key> id below.
        if (!this.aliases.has(key)) this.aliases.set(key, id);
      }
    }
  }

  resolve(key, section) {
    const id = section ? `${section}:${key}` : this.aliases.get(key);
    return id && this.entries.has(id) ? this.entries.get(id).url : null;
  }

  hasSource(source) {
    return typeof source === "string" && this.urls.has(source);
  }

  normalizeSource(source) {
    // Generated canvas data URLs and blob URLs must remain untouched. Managed
    // sources already have their final URL in the manifest.
    return source;
  }

  attach(image, source) {
    const url = this.normalizeSource(source);
    image.src = url;
    return url;
  }

  getAtlasRecord(key) {
    return this.recordForId(`s:${key}`);
  }

  recordForId(id) {
    const existing = this.records.get(id);
    if (existing && !existing.disposed) return existing;
    const entry = this.entries.get(id);
    if (!entry) return null;

    const image = new Image();
    const record = {
      id,
      key: entry.key,
      section: entry.section,
      url: entry.url,
      image,
      // `im` is the property consumed by the V2.9.3 atlas renderer.
      im: image,
      ok: false,
      bad: false,
      error: null,
      references: 0,
      disposed: false,
      promise: null,
    };
    this.records.set(id, record);
    image.src = entry.url;
    record.promise = this.decode(image).then(() => {
      if (!record.disposed) {
        record.ok = true;
        record.bad = false;
      }
      return record;
    }).catch((error) => {
      // Match the legacy contract: ok=true means decoding finished, while bad
      // tells _atlasDraw to invalidate the key instead of drawing a blank image.
      if (!record.disposed) {
        record.ok = true;
        record.bad = true;
        record.error = error instanceof Error ? error.message : String(error);
      }
      return record;
    });
    return record;
  }

  decode(image) {
    if (typeof image.decode === "function") return image.decode();
    return new Promise((resolve, reject) => {
      if (image.complete) {
        if (image.naturalWidth) resolve();
        else reject(new Error(`Image failed to load: ${image.src}`));
        return;
      }
      const loaded = () => { cleanup(); resolve(); };
      const failed = () => { cleanup(); reject(new Error(`Image failed to load: ${image.src}`)); };
      const cleanup = () => {
        image.removeEventListener("load", loaded);
        image.removeEventListener("error", failed);
      };
      image.addEventListener("load", loaded, { once: true });
      image.addEventListener("error", failed, { once: true });
    });
  }

  /** Load an atlas key and await its decode. Failures are recorded, not thrown. */
  async load(key) {
    const record = this.getAtlasRecord(key);
    if (!record) throw new Error(`Unknown atlas resource: ${key}`);
    return record.promise;
  }

  async preload(keys) {
    return Promise.all(keys.map((key) => this.load(key)));
  }

  retain(key) {
    const record = this.getAtlasRecord(key);
    if (!record) throw new Error(`Unknown atlas resource: ${key}`);
    record.references += 1;
    return record;
  }

  release(key) {
    const record = this.getAtlasRecord(key);
    if (!record) return null;
    record.references = Math.max(0, record.references - 1);
    return record;
  }

  /**
   * Explicit lifecycle operation for modular owners. Unreferenced records are
   * released only when requested; normal navigation never prunes in-use art.
   */
  prune({ force = false } = {}) {
    const removed = [];
    for (const [id, record] of this.records) {
      if (record.references === 0 && (force || record.bad)) {
        this.disposeRecord(id, record);
        removed.push(id);
      }
    }
    return removed;
  }

  disposeRecord(id, record = this.records.get(id)) {
    if (!record || record.disposed) return;
    record.disposed = true;
    record.image.onload = null;
    record.image.onerror = null;
    this.records.delete(id);
  }

  clear() {
    for (const [id, record] of this.records) this.disposeRecord(id, record);
  }

  stats() {
    let loaded = 0;
    let failed = 0;
    let cachedBytes = 0;
    for (const record of this.records.values()) {
      if (record.bad) failed += 1;
      else if (record.ok) loaded += 1;
      if (record.ok) cachedBytes += this.entries.get(record.id)?.bytes || 0;
    }
    return {
      manifestResources: this.entries.size,
      cachedRecords: this.records.size,
      loaded,
      failed,
      cachedBytes,
      manifestBytes: [...this.entries.values()].reduce((sum, entry) => sum + entry.bytes, 0),
    };
  }
}
