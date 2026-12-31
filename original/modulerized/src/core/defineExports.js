/** Define read-only getters on a namespace object without changing its identity. */
export function defineExports(target, getters) {
  for (const key in getters) {
    Object.defineProperty(target, key, { get: getters[key], enumerable: true });
  }
}
