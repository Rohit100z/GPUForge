import { createContext, useContext, useState, type ReactNode } from 'react'
import { Check, Copy, ArrowUpRight } from 'lucide-react'
import { Button } from './Button'
import { type Row, type Job, jobs, fmt, names, csv } from './data'
export const repo = 'https://github.com/Rohit100z/GPUForge'
export const revision = import.meta.env.SOURCE_REVISION
export const file = (s: string) => repo + '/blob/' + revision + '/' + s
export function go(page: string, params: Record<string, string> = {}) {
  const query = new URLSearchParams(Object.entries(params).filter(([, v]) => v)).toString()
  location.hash = '/' + page + (query ? '?' + query : '')
}
export type Params = Record<string, string>
export const Context = createContext<{
  rows: Row[]
  query: Params
  uploads: Record<string, Row[]>
  remove: (s: string) => void
  upload: () => void
}>({ rows: [], query: {}, uploads: {}, remove: () => {}, upload: () => {} })
export const useForge = () => useContext(Context)
export const results = (rows: Row[], job: Job) =>
  rows.filter((r) => r.phase === '6' && r.job === job)
export function sample(rows: Row[], job: Job) {
  const list = results(rows, job)
  const cpu = list
    .filter((r) => r.backend === 'CPU' && r.valid)
    .sort((a, b) => a.total!.median_ms! - b.total!.median_ms!)[0]
  const gpu = list.find((r) => r.a === (job === 'matmul' ? 'opencl_tiled' : 'opencl'))!
  return { cpu, gpu, list }
}
export const links = Object.keys(jobs) as Job[]
export function Head({
  title,
  description,
  children,
}: {
  title: string
  description: string
  children?: ReactNode
}) {
  return (
    <div className="heading">
      <div>
        <h1>{title}</h1>
        <p>{description}</p>
      </div>
      {children}
    </div>
  )
}
export function Code({ value }: { value: string }) {
  const [state, set] = useState('')
  return (
    <div className="code">
      <code>
        {value.split(/(--[\w-]+|\b\d+\b)/g).map((s, i) => (
          <span key={i} className={s.startsWith('--') ? 'mint' : /^\d/.test(s) ? 'amber' : ''}>
            {s}
          </span>
        ))}
      </code>
      <Button
        variant="ghost"
        size="icon"
        title="Copy command"
        aria-label="Copy command"
        onClick={async () => {
          try {
            await navigator.clipboard.writeText(value)
            set('Copied')
          } catch {
            set('Select the text to copy')
          }
          setTimeout(() => set(''), 1800)
        }}
      >
        {state === 'Copied' ? <Check /> : <Copy />}
      </Button>
      <span role="status">{state}</span>
    </div>
  )
}
export function Facts({ items }: { items: Record<string, ReactNode> }) {
  return (
    <dl>
      {Object.entries(items).map(([key, value]) => (
        <div key={key}>
          <dt>{key}</dt>
          <dd>{value ?? '—'}</dd>
        </div>
      ))}
    </dl>
  )
}
export function External({ url, children }: { url: string; children: ReactNode }) {
  return (
    <a className="external" href={url} target="_blank" rel="noreferrer">
      {children}
      <ArrowUpRight size={14} />
    </a>
  )
}
export function summary(r: Row) {
  return {
    source: r.source,
    schema: r.v,
    workload: r.job,
    size: r.size,
    algorithm: names[r.a],
    backend: r.backend,
    mode: r.mode,
    device: r.device,
    validation: r.status,
    compute_mean_ms: r.compute?.mean_ms,
    compute_median_ms: r.compute?.median_ms,
    total_mean_ms: r.total?.mean_ms,
    total_median_ms: r.total?.median_ms,
    kernel_mean_ms: r.kernel?.mean_ms,
    write_mean_ms: r.write?.mean_ms,
    read_mean_ms: r.read?.mean_ms,
    GFLOPS: r.flops,
    GB_s: r.bandwidth,
    Mitems_s: r.rate,
    max_abs_error: r.error,
    workers: r.c.thread_count,
    tile: r.tile,
    group: r.group,
    seed: r.c.seed,
    commit: r.m.git_commit,
    profiling: r.old ? 'superseded' : 'see source',
  }
}
export function download(rows: Row[], format: 'csv' | 'json') {
  const a = document.createElement('a')
  a.href = URL.createObjectURL(
    new Blob([format === 'csv' ? csv(rows.map(summary)) : JSON.stringify(rows, null, 2)], {
      type: format === 'csv' ? 'text/csv' : 'application/json',
    }),
  )
  a.download = 'gpuforge-view.' + format
  a.click()
  setTimeout(() => URL.revokeObjectURL(a.href), 500)
}
export function Stats({ r }: { r: Row }) {
  return (
    <Facts
      items={{
        'Mean / median (ms)': fmt(r.compute?.mean_ms) + ' / ' + fmt(r.compute?.median_ms),
        'Min / max (ms)': fmt(r.compute?.minimum_ms) + ' / ' + fmt(r.compute?.maximum_ms),
        'Std. dev. (ms)': fmt(r.compute?.standard_deviation_ms),
        'End to end (median)': fmt(r.total?.median_ms) + ' ms',
        'Max absolute error': fmt(r.error),
        Validation: r.status,
      }}
    />
  )
}
