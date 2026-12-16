export const range = (n: number) => Array.from({ length: n }, (_, i) => i)
export function matrix(n: number, t: number, step: number) {
  const a = (i: number, k: number) => 1 + ((i * 3 + k * 2) % 5)
  const b = (k: number, j: number) => 1 + ((k + 3 * j) % 4)
  const blocks = Math.ceil(n / t),
    tiled = t > 1,
    stages = tiled ? t + 3 : 1
  const length = blocks ** 3 * stages
  const done = step >= length,
    position = Math.min(step, length - 1)
  const batch = Math.floor(position / stages),
    phase = position % stages
  const group = Math.floor(batch / blocks),
    x = (group % blocks) * t,
    y = Math.floor(group / blocks) * t,
    k = (batch % blocks) * t
  const partial = done ? n : Math.min(n, k + (tiled ? Math.min(t, Math.max(0, phase - 1)) : 0))
  const dot = (i: number, j: number, limit: number) =>
    range(limit).reduce((sum, u) => sum + a(i, u) * b(u, j), 0)
  const output = range(n * n).map((index) => {
    const i = Math.floor(index / n),
      j = index % n,
      g = Math.floor(i / t) * blocks + Math.floor(j / t)
    return g < group || done ? dot(i, j, n) : g === group ? dot(i, j, partial) : null
  })
  const count = range(n * n).reduce((sum, index) => {
    const g = Math.floor(index / n / t) * blocks + Math.floor((index % n) / t)
    return sum + (g < group || done ? n : g === group ? partial : 0)
  }, 0)
  const tile = (left: boolean) =>
    range(t * t).map((p) => {
      const i = (left ? y : k) + Math.floor(p / t),
        j = (left ? k : x) + (p % t)
      return i < n && j < n ? (left ? a(i, j) : b(i, j)) : null
    })
  return {
    n,
    t,
    x,
    y,
    k,
    phase,
    partial,
    a,
    b,
    output,
    group,
    count,
    done,
    length,
    tile,
    action: done
      ? 'Output complete'
      : !tiled
        ? 'Multiply and accumulate'
        : phase === 0
          ? 'Cooperative load'
          : phase === 1
            ? 'Barrier · tiles ready'
            : phase === t + 2
              ? 'Barrier · safe to overwrite'
              : 'Accumulate local k = ' + (phase - 2),
  }
}
export function reduction(n: number, group: number) {
  let values = range(n).map((i) => (i % 7) + 1),
    pass = 1,
    ops = 0
  const states: { values: (number | null)[]; pass: number; ops: number; action: string }[] = []
  while (values.length > 1) {
    const padded = range(Math.ceil(values.length / group) * group).map((i) => values[i] ?? 0)
    const active: (number | null)[] = [...padded]
    states.push({
      values: [...active],
      pass,
      ops,
      action: 'Load · ' + (padded.length - values.length) + ' padded zeroes',
    })
    for (let stride = group / 2; stride >= 1; stride /= 2) {
      for (let i = 0; i < padded.length; i += group)
        for (let j = 0; j < stride; j++) {
          active[i + j] = active[i + j]! + active[i + j + stride]!
          active[i + j + stride] = null
          ops++
        }
      states.push({ values: [...active], pass, ops, action: 'Barrier and add · stride ' + stride })
    }
    values = active.filter((v): v is number => v !== null)
    pass++
  }
  states.push({ values, pass: pass - 1, ops, action: 'Final sum' })
  return states
}
export function access(n: number, order: string) {
  const stream: number[] = []
  if (order === 'blocked') {
    for (let ii = 0; ii < n; ii += 2)
      for (let kk = 0; kk < n; kk += 2)
        for (let jj = 0; jj < n; jj += 2)
          for (let i = ii; i < Math.min(n, ii + 2); i++)
            for (let k = kk; k < Math.min(n, kk + 2); k++)
              for (let j = jj; j < Math.min(n, jj + 2); j++) stream.push(k * n + j)
  } else
    for (let i = 0; i < n; i++)
      for (let j = 0; j < n; j++)
        for (let k = 0; k < n; k++) stream.push(order === 'ijk' ? k * n + j : j * n + k)
  const cache: number[] = []
  let misses = 0
  return stream.map((index) => {
    const line = Math.floor(index / 4),
      pos = cache.indexOf(line)
    if (pos >= 0) cache.splice(pos, 1)
    else misses++
    cache.unshift(line)
    cache.length = Math.min(cache.length, 2)
    return { index, misses, hit: pos >= 0, cache: [...cache] }
  })
}
