import { useEffect, useState, useMemo, Fragment } from 'react'
import { Group, Panel, Separator } from 'react-resizable-panels'
import {
  useReactTable,
  getCoreRowModel,
  getSortedRowModel,
  flexRender,
  type ColumnDef,
  type SortingState,
} from '@tanstack/react-table'
import { motion } from 'motion/react'
import {
  Columns3,
  ArrowDownUp,
  RotateCcw,
  Filter as Funnel,
  ChevronRight,
  Download,
  Trash2,
} from 'lucide-react'
import { compatible, fmt, jobs, names, phaseLabels, type Row } from './data'
import { Head, Facts, go, useForge, download, External, file, type Params } from './shared'
import {
  fields,
  field,
  measures,
  matches,
  label,
  value,
  type Metric,
  type Filter,
  type Stat,
} from './explore'
import Chart from './Chart'
import { Button } from './Button'

function Details({ r }: { r: Row }) {
  const times = [
    ['CPU computation / GPU kernel', r.compute],
    ['End to end', r.total],
    ['Operation', r.operation],
    ['Input writes', r.write],
    ['Readback', r.read],
  ] as const
  return (
    <motion.div className="detail" initial={{ opacity: 0, y: -4 }} animate={{ opacity: 1, y: 0 }}>
      <h3>
        {r.source} · Schema {r.v} · {r.mode}
      </h3>
      {r.reason && <p>{r.reason}</p>}
      <table>
        <thead>
          <tr>
            {['Boundary (ms)', 'Mean', 'Median', 'Min', 'Max', 'Std dev'].map((x) => (
              <th key={x}>{x}</th>
            ))}
          </tr>
        </thead>
        <tbody>
          {times.map(
            ([name, t]) =>
              t && (
                <tr key={name}>
                  <td>{name}</td>
                  {[
                    t.mean_ms,
                    t.median_ms,
                    t.minimum_ms,
                    t.maximum_ms,
                    t.standard_deviation_ms,
                  ].map((n, i) => (
                    <td key={i}>{fmt(n, 5)}</td>
                  ))}
                </tr>
              ),
          )}
        </tbody>
      </table>
      <div className="split">
        <Facts
          items={{
            Device: r.device,
            Host: r.m.cpu_model,
            Build: [r.m.compiler, r.m.compiler_version, r.m.build_configuration].join(' '),
            'GPU build (ms)': fmt(r.g?.program_build_ms),
            'GPU tuning (ms)': fmt(r.g?.tuning_ms),
            'Buffers reused': r.g?.buffers_reused == null ? '—' : String(r.g.buffers_reused),
            Commit: r.m.git_commit,
            Recorded: r.m.timestamp_utc,
            Driver: r.g?.driver_version,
          }}
        />
        <Facts
          items={{
            Seed: r.c.seed,
            'Warmups / repeats': r.c.warmup_iterations + ' / ' + r.c.repetitions,
            'Configured CPU workers': r.c.thread_count,
            'Local / global': [r.group ?? 'auto', r.g?.global_work_size.join(' × ') ?? '—'].join(
              ' / ',
            ),
            'Max absolute error': r.error,
            'Abs / rel tolerance': r.c.absolute_tolerance + ' / ' + r.c.relative_tolerance,
          }}
        />
      </div>
      {!r.phase.startsWith('local') && (
        <External url={file('benchmarks/data/' + r.source)}>Source JSON</External>
      )}
    </motion.div>
  )
}
function Grid({
  rows,
  metric,
  stat,
  all,
}: {
  rows: Row[]
  metric: Metric
  stat: Stat
  all: Row[]
}) {
  const [sorting, sort] = useState<SortingState>([]),
    [open, setOpen] = useState('')
  const [visibility, visible] = useState<Record<string, boolean>>({ source: false, mode: false })
  const columns = useMemo<ColumnDef<Row>[]>(
    () => [
      {
        header: 'Algorithm',
        accessorFn: label,
        cell: (x) => (
          <button
            aria-expanded={open === x.row.id}
            onClick={() => setOpen(open === x.row.id ? '' : x.row.id)}
          >
            <ChevronRight size={14} />
            <i className={x.row.original.backend} />
            {x.getValue<string>()}
          </button>
        ),
      },
      { header: 'Workload', accessorFn: (r) => jobs[r.job] },
      { header: 'Input', accessorKey: 'size' },
      { header: 'Backend', accessorKey: 'backend' },
      { header: 'Report', accessorKey: 'source' },
      { header: 'Mode', accessorKey: 'mode' },
      ...[
        ...new Set<Metric>([
          metric,
          'total',
          'compute',
          'kernel',
          'flops',
          'bandwidth',
          'rate',
          'ratio',
          'error',
        ]),
      ]
        .filter((m) => rows.some((r) => value(r, m, stat, all) != null))
        .map((m) => ({
          id: m,
          header: measures[m][0] + (measures[m][1] === 'ms' ? ' (ms)' : ' · ' + measures[m][1]),
          accessorFn: (r: Row) => value(r, m, stat, all) ?? undefined,
          sortUndefined: 'last' as const,
          cell: ({ getValue }: { getValue: () => unknown }) => fmt(getValue() as number),
        })),
      { header: 'Validation', accessorKey: 'status' },
    ],
    [metric, stat, all, rows, open],
  )
  const table = useReactTable({
    data: rows,
    columns,
    state: { sorting, columnVisibility: visibility },
    onSortingChange: sort,
    onColumnVisibilityChange: visible,
    getCoreRowModel: getCoreRowModel(),
    getSortedRowModel: getSortedRowModel(),
  })
  const [limit, more] = useState(50)
  return (
    <section className="grid-panel">
      <div className="section-title">
        <h2>Measurements</h2>
        <code>{rows.length} rows</code>
        <details className="menu ml-auto">
          <summary>
            <Columns3 /> Columns
          </summary>
          <div>
            {table
              .getAllLeafColumns()
              .slice(1)
              .map((c) => (
                <label key={c.id}>
                  <input
                    type="checkbox"
                    checked={c.getIsVisible()}
                    onChange={c.getToggleVisibilityHandler()}
                  />
                  {String(c.columnDef.header)}
                </label>
              ))}
          </div>
        </details>
      </div>
      <div className="scroll">
        <table>
          <thead>
            {table.getHeaderGroups().map((g) => (
              <tr key={g.id}>
                {g.headers.map((h) => (
                  <th
                    key={h.id}
                    aria-sort={
                      h.column.getIsSorted() === 'asc'
                        ? 'ascending'
                        : h.column.getIsSorted()
                          ? 'descending'
                          : 'none'
                    }
                  >
                    <button onClick={h.column.getToggleSortingHandler()}>
                      {String(h.column.columnDef.header)}
                      <ArrowDownUp size={12} />
                    </button>
                  </th>
                ))}
              </tr>
            ))}
          </thead>
          <tbody>
            {table
              .getRowModel()
              .rows.slice(0, limit)
              .map((r) => (
                <Fragment key={r.id}>
                  <tr>
                    {r.getVisibleCells().map((c) => (
                      <td key={c.id}>{flexRender(c.column.columnDef.cell, c.getContext())}</td>
                    ))}
                  </tr>
                  {open === r.id && (
                    <tr>
                      <td colSpan={r.getVisibleCells().length}>
                        <Details r={r.original} />
                      </td>
                    </tr>
                  )}
                </Fragment>
              ))}
          </tbody>
        </table>
        {rows.length > limit && <Button onClick={() => more(limit + 50)}>Show more records</Button>}
      </div>
    </section>
  )
}
export default function Explorer() {
  const { query: q, rows, uploads, upload, remove } = useForge()
  const dataset = q.dataset || '6',
    allData = useMemo(
      () => ({
        ...Object.fromEntries(
          Object.keys(phaseLabels).map((p) => [p, rows.filter((r) => r.phase === p)]),
        ),
        ...uploads,
      }),
      [uploads, rows],
    )
  const primary = Object.hasOwn(allData, dataset) ? allData[dataset] : []
  const compare = Object.entries(allData).filter(
    ([id, list]) =>
      dataset !== id && list.some((a) => primary.some((b) => compatible(a, b) && a.a === b.a)),
  )
  const extra = compare.find(([k]) => k === q.compare)?.[1]
  const source = extra
    ? [
        ...primary.filter((a) => extra.some((b) => a.a === b.a && compatible(a, b))),
        ...extra.filter((a) => primary.some((b) => a.a === b.a && compatible(a, b))),
      ]
    : primary
  const filtered = source.filter((r) => matches(r, q))
  const update = (patch: Params) => go('benchmarks', { ...q, ...patch, export: '' })
  const [expanded, expand] = useState(false)
  const stat: Stat =
    q.stat === 'mean_ms' ||
    (!q.stat && filtered.length > 0 && !filtered.some((r) => r.total?.median_ms != null))
      ? 'mean_ms'
      : 'median_ms'
  const choices = (Object.keys(measures) as Metric[]).filter((k) =>
    filtered.some((r) => value(r, k, stat, source) != null),
  )
  const metric = choices.find((k) => k === q.metric) ?? choices[0] ?? 'total'
  const timed = measures[metric][1] === 'ms' || metric === 'ratio'
  const log = q.scale === 'log' && filtered.every((r) => (value(r, metric, stat, source) ?? 1) > 0)
  const doExport = (f: 'csv' | 'json') => {
    if (filtered.length) download(filtered, f)
  }
  useEffect(() => {
    const exportAction = (e: Event) => {
      if (filtered.length) download(filtered, (e as CustomEvent).detail)
    }
    window.addEventListener('forge-export', exportAction)
    if (q.export === 'csv' || q.export === 'json') {
      if (filtered.length) download(filtered, q.export)
      history.replaceState(null, '', location.href.replace(/&export=(csv|json)/, ''))
      window.dispatchEvent(new Event('hashchange'))
    }
    return () => window.removeEventListener('forge-export', exportAction)
  }, [filtered, q.export])
  const visible = filtered.filter((r) => value(r, metric, stat, source) != null)
  const backends = [...new Set(visible.map((r) => r.backend))]
  const keys = Object.keys(fields) as Filter[]
  const ids = [...new Set(visible.map((r) => r.source))]
  const sourceLabel = (r: Row) =>
    extra
      ? r.phase === dataset
        ? 'A · '
        : 'B · '
      : ids.length > 1
        ? (r.job === 'matmul' ? r.c.rows + '²' : jobs[r.job]) + '\n'
        : ''
  return (
    <>
      <Head
        title="Benchmark Explorer"
        description={
          (phaseLabels[dataset] ?? primary[0]?.source ?? 'Missing local report') +
          ' · ' +
          primary.length +
          ' native records'
        }
      >
        <div className="toolbar">
          <Button onClick={() => go('benchmarks', { dataset })}>
            <RotateCcw /> Reset
          </Button>
          <Button disabled={!filtered.length} onClick={() => doExport('csv')}>
            <Download />
            CSV
          </Button>
          <Button disabled={!filtered.length} onClick={() => doExport('json')}>
            JSON
          </Button>
        </div>
      </Head>
      <div className="filters">
        {keys.map((k, i) => {
          const options = [...new Set(source.map((r) => field(r, k)).filter(Boolean))]
          if ((!options.length && !q[k]) || (i > 2 && !expanded && !q[k])) return null
          return (
            <label key={k}>
              {fields[k]}
              <select
                aria-label={fields[k]}
                value={q[k] || ''}
                onChange={(e) =>
                  update({
                    [k]: e.target.value,
                    ...(k === 'job' ? { size: '', a: '', hide: '' } : {}),
                  })
                }
              >
                <option value="">All</option>
                {options.map((x) => (
                  <option key={x} value={x}>
                    {k === 'job' ? jobs[x as keyof typeof jobs] : k === 'a' ? names[x] : x}
                  </option>
                ))}
              </select>
            </label>
          )
        })}
        <Button aria-expanded={expanded} onClick={() => expand(!expanded)}>
          <Funnel />
          {expanded ? 'Fewer filters' : 'More filters'}
        </Button>
        {compare.length > 0 && (
          <label>
            Compatible reports
            <select
              value={q.compare || ''}
              onChange={(e) => go('benchmarks', { dataset, compare: e.target.value })}
            >
              <option value="">No comparison</option>
              {compare.map(([id, r]) => (
                <option key={id} value={id}>
                  {phaseLabels[id] ?? r[0].source}
                </option>
              ))}
            </select>
          </label>
        )}
        <Button onClick={upload}>Import</Button>
        {uploads[dataset] && (
          <Button onClick={() => remove(dataset)}>
            <Trash2 /> Remove
          </Button>
        )}
      </div>
      {source.some((r) => r.old) && (
        <p className="amber">
          Historical GPU profiling · Superseded event durations and derived rates are excluded. Host
          totals remain visible.
        </p>
      )}
      {dataset === '3' && (
        <p className="amber">
          Historical CPU sweep · Only compare matching dimensions and configurations.
        </p>
      )}
      {extra && (
        <p>
          A = {primary[0]?.source} collection · B = {extra[0].source} collection. Only matching
          algorithms and configurations are shown. No cross-report speedups.
        </p>
      )}
      {source.length > 0 && (
        <div className="toolbar">
          {[
            ...new Set(source.filter((r) => matches(r, { ...q, hide: '', a: '' })).map((r) => r.a)),
          ].map((a) => {
            const hidden = new Set(q.hide?.split(',').filter(Boolean))
            return (
              <button
                className="toggle"
                key={a}
                aria-pressed={!hidden.has(a) && (!q.a || q.a === a)}
                onClick={() => {
                  if (hidden.has(a)) hidden.delete(a)
                  else hidden.add(a)
                  update({ hide: [...hidden].join(','), a: '' })
                }}
              >
                {names[a]}
              </button>
            )
          })}
        </div>
      )}
      {!filtered.length ? (
        <section className="pad">
          <h2>No matching records</h2>
          <p>Reset the filters or reimport a local file after a refresh.</p>
        </section>
      ) : (
        <Group orientation="vertical" className="panels" style={{ height: 'max(680px, 79vh)' }}>
          <Panel minSize="255px" defaultSize="49%">
            <section className="grid-panel">
              <div className="section-title">
                <select
                  aria-label="Metric"
                  value={metric}
                  onChange={(e) => update({ metric: e.target.value })}
                >
                  {choices.map((k) => (
                    <option value={k} key={k}>
                      {measures[k][0]}
                    </option>
                  ))}
                </select>
                {timed && (
                  <select
                    aria-label="Statistic"
                    value={stat}
                    onChange={(e) => update({ stat: e.target.value })}
                  >
                    <option value="median_ms">Median</option>
                    <option value="mean_ms">Mean</option>
                  </select>
                )}
                <button
                  className="toggle ml-auto"
                  aria-pressed={log}
                  disabled={visible.some((r) => value(r, metric, stat, source) === 0)}
                  onClick={() => update({ scale: log ? '' : 'log' })}
                >
                  Log scale
                </button>
              </div>
              {visible.length ? (
                <Chart
                  stack={!log}
                  log={log}
                  unit={measures[metric][1]}
                  labels={visible.map((r) => sourceLabel(r) + label(r))}
                  series={backends.map((b) => ({
                    name: b,
                    color: b === 'GPU' ? '#76bba0' : '#8493ac',
                    data: visible.map((r) =>
                      r.backend === b ? value(r, metric, stat, source) : null,
                    ),
                  }))}
                />
              ) : (
                <p className="pad">
                  No applicable measurements. Expand records for validation details.
                </p>
              )}
            </section>
          </Panel>
          <Separator className="grip" aria-label="Resize chart and table" />
          <Panel minSize="180px">
            <Grid
              key={JSON.stringify(q)}
              rows={filtered}
              metric={metric}
              stat={stat}
              all={source}
            />
          </Panel>
        </Group>
      )}
      {uploads[dataset] && (
        <p className="amber">
          Local report · provenance and profiling boundaries are supplied by the file. No
          independent hardware verification.
        </p>
      )}
      <p>
        Totals include input generation. Computation uses CPU wall time or GPU events. Rates use
        means. Ratios compare valid totals to serial CPU in the same report. Missing values are
        shown as —. Exports are analysis views. <a href="#/docs?topic=method">Timing guide</a>
      </p>
      {ids.length > 1 && !extra && (
        <details>
          <summary>Chart report key</summary>
          {ids.map((s, i) => (
            <p key={s}>
              {i + 1} · {s}
            </p>
          ))}
        </details>
      )}
    </>
  )
}
