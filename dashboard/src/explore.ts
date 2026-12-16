import { type Row, speed, names } from './data'
import type { Params } from './shared'
export const fields = {
  job: 'Workload',
  backend: 'Backend',
  a: 'Algorithm',
  size: 'Dimensions / length',
  threads: 'CPU workers',
  tile: 'GPU tile',
  group: 'Local workgroup',
  device: 'Hardware',
  status: 'Validation',
  source: 'Report',
}
export type Filter = keyof typeof fields
export function field(r: Row, key: Filter) {
  return key === 'threads' ? String(r.c.thread_count) : String(r[key] ?? '')
}
export function matches(r: Row, q: Params) {
  return (
    (Object.keys(fields) as Filter[]).every((key) => !q[key] || field(r, key) === q[key]) &&
    (!q.hide || !q.hide.split(',').includes(r.a))
  )
}
export const measures = {
  total: ['End to end', 'ms'],
  compute: ['Computation', 'ms'],
  kernel: ['GPU kernel', 'ms'],
  operation: ['GPU operation', 'ms'],
  write: ['Input writes', 'ms'],
  read: ['Result read', 'ms'],
  flops: ['Compute rate', 'GFLOPS'],
  rate: ['Throughput', 'M items/s'],
  bandwidth: ['Bandwidth', 'GB/s'],
  ratio: ['Speedup vs serial', '×'],
  error: ['Max abs. error', 'FP32'],
}
export type Metric = keyof typeof measures
export type Stat = 'mean_ms' | 'median_ms'
export function value(r: Row, m: Metric, stat: Stat, all: Row[]) {
  if (!r.valid && m !== 'error') return null
  if (m === 'ratio') {
    const candidates = all.filter(
      (t) =>
        t.source === r.source &&
        t.phase === r.phase &&
        t.a === 'naive' &&
        t.m.timestamp_utc === r.m.timestamp_utc,
    )
    return candidates.length === 1 ? (speed(candidates[0], r, stat) ?? null) : null
  }
  if (m === 'error' || m === 'bandwidth' || m === 'flops' || m === 'rate') return r[m] ?? null
  return r[m]?.[stat] ?? null
}
export function label(r: Row) {
  return names[r.a] + (r.tile ? ' t' + r.tile : '')
}
