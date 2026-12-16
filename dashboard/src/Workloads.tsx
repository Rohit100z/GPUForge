import { useState, useEffect, useRef } from 'react'
import { motion } from 'motion/react'
import { jobs, fmt, names, type Job } from './data'
import { Head, Code, External, file, links, useForge, sample, go, Facts } from './shared'
import { Button } from './Button'
const guides: Record<Job, string[]> = {
  matmul: [
    'Form each output by taking a row–column dot product.',
    'O(MKN)',
    'Choose loop reordering, blocked multiplication, row parallelism or SSE2.',
    'One work-item per output. A tiled group shares two input blocks.',
    'Adjacent columns are contiguous. Tiling reuses values across outputs.',
  ],
  'vector-add': [
    'Add equal-length signals element by element.',
    'O(N)',
    'Split adjacent indices among workers.',
    'One addition per work-item.',
    'Two streaming reads, one write.',
  ],
  'vector-multiply': [
    'Apply independent gains to a signal.',
    'O(N)',
    'Multiply pairs in contiguous ranges.',
    'Each lane multiplies corresponding inputs.',
    'Two reads and one write per position.',
  ],
  'dot-product': [
    'Reduce pairwise products to a similarity score.',
    'O(N)',
    'Accumulate in double and combine worker sums.',
    'Multiply on the first pass, then reduce FP32 partials in local memory.',
    'Two input vectors and a shrinking tree of partial sums.',
  ],
  sum: [
    'Collapse a vector to one scalar.',
    'O(N)',
    'Merge double-precision worker subtotals.',
    'Halve active lanes after each local barrier. Reduce group outputs in subsequent launches.',
    'One input stream. Inactive lanes contribute zero.',
  ],
  transpose: [
    'Reorder rows as columns without changing values.',
    'O(RC)',
    'Write output[x, y] from input[y, x].',
    'Map each work-item to a grid coordinate.',
    'Contiguous reads and strided writes.',
  ],
  grayscale: [
    'Convert packed RGB to a single intensity channel.',
    'O(HW)',
    'Weight red, green and blue by 0.299, 0.587 and 0.114.',
    'Load three adjacent floats and take a vector dot product.',
    'Three packed input channels, one output channel.',
  ],
  'box-blur': [
    'Smooth high frequencies by averaging neighboring intensities.',
    'O(HW)',
    'Average a fixed 3 × 3 window.',
    'Each item computes one nine-sample average.',
    'Overlapping neighborhoods with replicated borders.',
  ],
  sobel: [
    'Estimate edges using the magnitude of two spatial gradients.',
    'O(HW)',
    'Apply horizontal and vertical Sobel masks.',
    'Each item computes both gradients and their Euclidean norm.',
    'Replicated borders. The output magnitude can exceed one.',
  ],
}
function Demo({ job }: { job: Job }) {
  const [period, change] = useState(24),
    canvas = useRef<HTMLCanvasElement>(null)
  useEffect(() => {
    const ctx = canvas.current!.getContext('2d')!,
      w = 192,
      h = 112
    const pixels = ctx.createImageData(w * 2 + 8, h)
    const set = (x: number, y: number, a: number[]) =>
      pixels.data.set([...a, 255], 4 * (y * (2 * w + 8) + x))
    const rgb = (x: number, y: number) =>
      (x - 92) ** 2 + (y - 50) ** 2 < 32 ** 2
        ? [244, 177, 91]
        : (Math.floor(x / period) + Math.floor(y / period)) % 2
          ? [40, 132, 112]
          : [42, 54, 79]
    const gray = (x: number, y: number) => {
      const [a, b, c] = rgb(Math.min(w - 1, Math.max(x, 0)), Math.min(h - 1, Math.max(y, 0)))
      return 0.299 * a + 0.587 * b + 0.114 * c
    }
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        const f = gray(x, y)
        set(x, y, job === 'grayscale' ? rgb(x, y) : [f, f, f])
        let sum = 0,
          gx = 0,
          gy = 0
        for (let j = -1; j <= 1; j++)
          for (let i = -1; i <= 1; i++) {
            const v = gray(x + i, y + j)
            sum += v
            gx += v * i * (j ? 1 : 2)
            gy += v * j * (i ? 1 : 2)
          }
        const v = job === 'grayscale' ? f : job === 'sobel' ? Math.hypot(gx, gy) : sum / 9
        set(w + 8 + x, y, [v, v, v])
      }
    ctx.putImageData(pixels, 0, 0)
  }, [job, period])
  return (
    <section className="pad stack">
      <h2>Input and output · browser demonstration</h2>
      <canvas
        ref={canvas}
        width="392"
        height="112"
        className="w-full"
        aria-label="Sample checkerboard and processed result"
      />
      <label>
        Pattern size · {period} px{' '}
        <input
          type="range"
          min="3"
          max="45"
          value={period}
          onChange={(e) => change(+e.target.value)}
        />
      </label>
      <p>
        Deterministic JavaScript model. Display values are clipped to 8 bits. Native benchmarks use
        FP32.
      </p>
    </section>
  )
}
export default function Workloads() {
  const { query, rows } = useForge(),
    job = links.find((k) => k === query.job) ?? 'matmul'
  const { list, gpu } = sample(rows, job),
    [desc, complexity, cpu, device, memory] = guides[job]
  const mat = job === 'matmul',
    image = ['grayscale', 'box-blur', 'sobel'].includes(job)
  const args = mat
    ? '--size 512 --algorithm all --tile-size 16'
    : '--backend opencl ' +
      (gpu.c.rows === 1 ? '--size ' + gpu.c.cols : '--rows ' + gpu.c.rows + ' --cols ' + gpu.c.cols)
  return (
    <>
      <Head
        title="Workload Explorer"
        description="Inspect execution strategies and validated Phase 6 results."
      >
        <Button onClick={() => go('benchmarks', { job })}>Compare algorithms</Button>
      </Head>
      <div className="tabs">
        {links.map((k) => (
          <button key={k} aria-pressed={job === k} onClick={() => go('workloads', { job: k })}>
            {jobs[k]}
          </button>
        ))}
      </div>
      <motion.div key={job} initial={{ opacity: 0 }} animate={{ opacity: 1 }} className="stack">
        <div className="split">
          <section className="pad stack">
            <h2>
              {jobs[job]} · {complexity}
            </h2>
            <p>{desc}</p>
            {[
              ['CPU', cpu],
              ['OpenCL', device],
              ['Memory', memory],
            ].map(([a, b]) => (
              <div key={a}>
                <h3>{a}</h3>
                <p>{b}</p>
              </div>
            ))}
            <div className="toolbar">
              <External
                url={file('src/cpu/' + (mat ? 'matrix_multiplication' : 'workload') + '.cpp')}
              >
                CPU source
              </External>
              <External
                url={file(
                  'kernels/opencl/' +
                    (mat ? 'matmul_tiled' : job === 'vector-add' ? 'vector_add' : 'workloads') +
                    '.cl',
                )}
              >
                Kernel source
              </External>
            </div>
          </section>
          {image ? (
            <Demo job={job} />
          ) : (
            <section className="pad stack">
              <h2>GPU measurement</h2>
              <Facts
                items={{
                  Shape: gpu.size,
                  'Kernel median': fmt(gpu.kernel?.median_ms) + ' ms',
                  'Total median': fmt(gpu.total?.median_ms) + ' ms',
                  'Max absolute error': fmt(gpu.error),
                  Validation: gpu.status,
                  'Local range': gpu.group ?? 'Runtime selected',
                }}
              />
              <a
                href={
                  '#/lab?model=' +
                  (mat ? 'tiling' : job === 'sum' || job === 'dot-product' ? 'reduction' : 'groups')
                }
              >
                View execution model →
              </a>
            </section>
          )}
        </div>
        <section className="scroll">
          <table>
            <thead>
              <tr>
                {[
                  'Implementation',
                  'Compute ms',
                  'Total ms',
                  ...(gpu.flops != null ? ['GFLOPS'] : []),
                  ...(gpu.rate != null ? ['M items/s', 'GB/s'] : []),
                  'Max error',
                  'Check',
                ].map((s) => (
                  <th key={s}>{s}</th>
                ))}
              </tr>
            </thead>
            <tbody>
              {list.map((r) => (
                <tr key={r.a}>
                  <td>{names[r.a]}</td>
                  <td>{fmt(r.compute?.median_ms)}</td>
                  <td>{fmt(r.total?.median_ms)}</td>
                  {gpu.flops != null && <td>{fmt(r.flops)}</td>}
                  {gpu.rate != null && (
                    <>
                      <td>{fmt(r.rate)}</td>
                      <td>{fmt(r.bandwidth)}</td>
                    </>
                  )}
                  <td>{fmt(r.error)}</td>
                  <td className="mint">{r.status}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </section>
        <p>
          Median times · rates from mean computation · {gpu.size} · absolute tolerance{' '}
          {gpu.c.absolute_tolerance} + relative tolerance {gpu.c.relative_tolerance} × |reference|.
        </p>
        <Code
          value={
            'gpuforge benchmark --workload ' +
            job +
            ' ' +
            args +
            ' --threads 4 --warmups 1 --repetitions 5'
          }
        />
      </motion.div>
    </>
  )
}
