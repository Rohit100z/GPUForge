import { useState } from 'react'
import Chart from './Chart'
import { fmt } from './data'
import { Head, Facts, useForge } from './shared'
import { Button } from './Button'
export default function Kernels() {
  const { rows } = useForge()
  const data = rows.filter((r) => r.phase === '5' && r.valid && r.backend === 'GPU')
  const sweep = data
    .filter((r) => r.source.startsWith('phase5_cpu_size_'))
    .sort((a, b) => a.c.rows - b.c.rows)
  const [size, choose] = useState(1024),
    [metric, set] = useState('Kernel'),
    [tile, change] = useState(32)
  const sizes = [...new Set(sweep.map((r) => r.c.rows))]
  const pair = data.filter(
    (r) =>
      r.source.startsWith(tile === 32 ? 'phase5_cpu_size_' : 'phase5_opencl_size_') &&
      r.c.rows === size,
  )
  const t = pair.find((r) => r.tile)!,
    g = t.g!
  const reuse = data.filter((r) => r.tile && r.source.includes('_reuse_'))
  const tuned = data.find((r) => r.tile && r.c.tune_opencl_workgroup)!
  const tiles = data.filter((r) => r.tile && r.source.startsWith('phase5_tile_'))
  const times = ['Writes', 'Kernel', 'Read', 'Host remainder']
  const series = times.map((name, i) => ({
    name,
    data: pair.map((r) => {
      const parts = [r.write!.mean_ms, r.kernel!.mean_ms, r.read!.mean_ms]
      return parts[i] ?? r.operation!.mean_ms - parts.reduce((a, b) => a + b, 0)
    }),
  }))
  return (
    <>
      <Head
        title="Kernel Analysis"
        description="Phase 5 · Intel Arc Graphics · Corrected profiling events"
      >
        <Button asChild>
          <a href="#/benchmarks?dataset=5&backend=GPU">Inspect records</a>
        </Button>
      </Head>
      <div className="split">
        <section className="pad stack">
          <div className="between">
            <h2>Scaling · 32 × 32 tiles</h2>
            <select
              aria-label="Scaling metric"
              value={metric}
              onChange={(e) => set(e.target.value)}
            >
              {['Kernel', 'End to end', 'GFLOPS', 'Max error'].map((k) => (
                <option key={k}>{k}</option>
              ))}
            </select>
          </div>
          <Chart
            labels={sizes.map((s) => s + '²')}
            line
            unit={metric === 'Max error' ? 'FP32' : metric === 'GFLOPS' ? metric : 'ms'}
            series={['Naive', 'Tiled'].map((name, i) => ({
              name,
              data: sweep
                .filter((r) => Boolean(r.tile) === Boolean(i))
                .map(
                  (r) =>
                    (metric === 'Kernel'
                      ? r.kernel?.median_ms
                      : metric === 'GFLOPS'
                        ? r.flops
                        : metric === 'Max error'
                          ? r.error
                          : r.total?.median_ms) ?? null,
                ),
            }))}
          />
          <p>
            Median times, mean-based GFLOPS. At 512² the tile-32 kernel was slightly slower. Local
            reuse costs barriers and can constrain residency.
          </p>
        </section>
        <section className="pad stack">
          <h2>Dedicated tile experiments</h2>
          <Chart
            labels={['8 × 8', '16 × 16', '32 × 32']}
            unit="ms"
            series={[512, 1024].map((n) => ({
              name: n + '²',
              data: [8, 16, 32].map(
                (k) => tiles.find((r) => r.c.rows === n && r.tile === k)?.kernel?.median_ms ?? null,
              ),
            }))}
          />
          <p>
            Tile 16 won both dedicated sweeps. The 512² tuner picked {tuned.tile} at{' '}
            {fmt(tuned.kernel?.median_ms)} ms after {fmt(tuned.g?.tuning_ms, 2)} ms of search.
          </p>
        </section>
      </div>
      <div className="split">
        <section className="pad stack">
          <div className="toolbar">
            <h2>Operation breakdown</h2>
            <select aria-label="Matrix size" value={size} onChange={(e) => choose(+e.target.value)}>
              {sizes.map((s) => (
                <option key={s} value={s}>
                  {s}²
                </option>
              ))}
            </select>
            <select aria-label="Tile" value={tile} onChange={(e) => change(+e.target.value)}>
              {[16, 32].map((k) => (
                <option key={k} value={k}>
                  Tile {k}
                </option>
              ))}
            </select>
          </div>
          <Chart stack unit="ms" labels={['Naive', 'Tiled']} series={series} />
          <p>
            Aggregated means, not a trace. Remainder = host operation minus device events. It
            includes setup, dispatch and waiting. Dispatch alone was not measured.
          </p>
        </section>
        <section className="pad stack">
          <h2>Tiled launch · {size}²</h2>
          <Facts
            items={{
              'Local workgroup': t.group,
              'Dynamic local memory': g.required_local_memory_bytes + ' B',
              'Device local memory': g.local_memory_bytes + ' B',
              'Kernel / device limit':
                g.kernel_max_work_group_size + ' / ' + g.device_max_work_group_size,
              'Preferred multiple': g.kernel_preferred_work_group_size_multiple,
              'Kernel median': fmt(t.kernel?.median_ms) + ' ms',
              'Total median': fmt(t.total?.median_ms) + ' ms',
              'Max abs. error': fmt(t.error),
            }}
          />
        </section>
      </div>
      <section className="pad stack">
        <h2>Buffer reuse · 512² at tile 16</h2>
        <div className="scroll">
          <table>
            <thead>
              <tr>
                <th>Reuse</th>
                <th>Mean operation</th>
                <th>Median kernel</th>
                <th>Median total</th>
              </tr>
            </thead>
            <tbody>
              {reuse.map((r) => (
                <tr key={r.source}>
                  <td>{r.c.reuse_opencl_buffers ? 'On' : 'Off'}</td>
                  <td>{fmt(r.operation?.mean_ms)} ms</td>
                  <td>{fmt(r.kernel?.median_ms)} ms</td>
                  <td>{fmt(r.total?.median_ms)} ms</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
        <p>
          Reuse reduced mean operation time but increased the separately sampled median total. Both
          runs wrote fresh inputs. System load was uncontrolled.
        </p>
      </section>
    </>
  )
}
