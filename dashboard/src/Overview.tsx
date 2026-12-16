import { useState } from 'react'
import {
  ArrowRight,
  ArrowUpRight,
  Check,
  ChevronRight,
  GitBranch,
  Cpu,
  SlidersHorizontal,
  Layers3,
} from 'lucide-react'
import { motion } from 'motion/react'
import { Button } from './Button'
import { jobs, names, fmt, speed, type Job } from './data'
import { Head, links, sample, useForge, go, repo } from './shared'
export function Die() {
  const lines = Array.from({ length: 12 }, (_, i) => i)
  return (
    <svg
      className="die"
      viewBox="0 0 300 186"
      aria-label="Illustration of a parallel processor with a tiled compute array"
      role="img"
    >
      <defs>
        <pattern id="dots" width="12" height="12" patternUnits="userSpaceOnUse">
          <circle cx="2" cy="2" r=".8" fill="#4b5855" />
        </pattern>
        <pattern id="pads" width="6" height="6" patternUnits="userSpaceOnUse">
          <rect width="2" height="2" x="2" y="2" fill="#588172" />
        </pattern>
      </defs>
      <rect width="300" height="186" fill="url(#dots)" opacity=".54" />
      <g
        transform="translate(150 108) scale(1 .55) rotate(45)"
        stroke="#558472"
        strokeWidth=".9"
        fill="none"
      >
        {[0, 90, 180, 270].map((angle) => (
          <g key={angle} transform={'rotate(' + angle + ')'}>
            {lines.map((i) => (
              <path
                key={i}
                opacity={0.3 + (i % 3) * 0.18}
                d={
                  'M ' +
                  (i * 11 - 61) +
                  ' 65v' +
                  (12 + (i % 4) * 5) +
                  'l' +
                  (i < 6 ? -15 : 15) +
                  ' 15v' +
                  (20 + (i % 5) * 13)
                }
              />
            ))}
          </g>
        ))}
      </g>
      {[108, 101, 94, 87, 80, 73].map((y, i) => (
        <g
          key={y}
          transform={'translate(150 ' + y + ') scale(1 .55) rotate(45)'}
          stroke={i === 5 ? '#91ceb4' : '#59786c'}
          strokeWidth="1.2"
        >
          <rect
            x="-71"
            y="-71"
            width="142"
            height="142"
            rx="4"
            fill={i === 5 ? '#203f36' : '#182723'}
          />
          {i === 5 && (
            <>
              <rect x="-66" y="-66" width="132" height="132" fill="url(#pads)" stroke="#436a5c" />
              <rect x="-55" y="-55" width="110" height="110" fill="#142d27" />
              {Array.from({ length: 64 }, (_, j) => (
                <rect
                  key={j}
                  x={-50 + (j % 8) * 12.7}
                  y={-50 + Math.floor(j / 8) * 12.7}
                  width="10"
                  height="10"
                  rx="1"
                  stroke="#7dbca3"
                  fill={j % 8 < 4 && j < 32 ? '#65ac8c' : '#30604f'}
                />
              ))}
            </>
          )}
        </g>
      ))}
    </svg>
  )
}
export default function Overview() {
  const { rows } = useForge()
  const [job, set] = useState<Job>('matmul')
  const { cpu, gpu } = sample(rows, job)
  const ratio = speed(cpu, gpu)!
  const best = Math.max(cpu.total!.median_ms!, gpu.total!.median_ms!)
  const device = sample(rows, 'matmul').gpu.g!
  const explore = () => go('benchmarks', { job })
  return (
    <>
      <Head
        title="Performance overview"
        description="Native CPU and OpenCL measurements across nine compute workloads."
      >
        <Button variant="default" onClick={explore}>
          Explore benchmarks <ArrowRight />
        </Button>
      </Head>
      <div className="split overview">
        <section className="feature">
          <div className="section-title">
            <h2>End-to-end comparison</h2>
            <select
              aria-label="Featured workload"
              value={job}
              onChange={(e) => set(e.target.value as Job)}
            >
              {links.map((k) => (
                <option key={k} value={k}>
                  {jobs[k]}
                </option>
              ))}
            </select>
          </div>
          <div className="feature-body">
            <div className="flex items-center gap-4">
              <strong className={'hero-number ' + (ratio >= 1 ? 'mint' : '')}>
                {fmt(ratio, 2)}×
              </strong>
              <div>
                <b>GPU speedup</b>
                <p>
                  vs. {names[cpu.a]} · {cpu.c.thread_count} CPU threads
                </p>
              </div>
            </div>
            {[cpu, gpu].map((r) => (
              <div key={r.a} className="measure">
                <div className="between">
                  <span>
                    <i className={r.backend} />
                    {r.backend === 'CPU'
                      ? 'CPU / ' + names[r.a]
                      : 'GPU / ' + (r.a === 'opencl_tiled' ? 'OpenCL tiled' : 'OpenCL')}
                  </span>
                  <code>{fmt(r.total!.median_ms, 2)} ms</code>
                </div>
                <div className="track">
                  <motion.div
                    initial={false}
                    style={{ transformOrigin: 'left' }}
                    animate={{ scaleX: r.total!.median_ms! / best }}
                    className={r.backend}
                  />
                </div>
              </div>
            ))}
            <div className="measure-note">
              <span>GPU kernel only</span>
              <code>{fmt(gpu.kernel?.median_ms)} ms</code>
            </div>
          </div>
          <div className="strip">
            <span>{cpu.size}</span>
            <span>Median of {cpu.c.repetitions}</span>
            <span>FP32</span>
            <span className="mint ml-auto flex items-center gap-1">
              <Check size={14} />
              Validated
            </span>
          </div>
        </section>
        <section className="system">
          <div className="section-title">
            <h2>Test platform</h2>
            <button aria-label="View hardware" onClick={() => go('hardware')}>
              <ArrowUpRight size={17} />
            </button>
          </div>
          <Die />
          <div className="spec">
            <div>
              <Cpu />
              <span>Intel Core Ultra 7 155H</span>
              <code>{gpu.m.logical_cpu_count} LP</code>
            </div>
            <div>
              <Layers3 />
              <span>{device.device_name.replaceAll('(R)', '').replace('(TM)', '')}</span>
              <code>{device.device_version.replace(' NEO', '')}</code>
            </div>
          </div>
        </section>
      </div>
      <section className="runlist">
        <div className="section-title">
          <h2>Workload results</h2>
          <span className="subtle hide-narrow">Phase 6 · Median latency</span>
          <Button className="ml-auto" variant="ghost" onClick={() => go('benchmarks')}>
            <SlidersHorizontal />
            All results
          </Button>
        </div>
        <div className="scroll">
          <table>
            <thead>
              <tr>
                <th>Workload</th>
                <th>Input shape</th>
                <th>
                  <i className="CPU" />
                  CPU · 4T
                </th>
                <th>
                  <i className="GPU" />
                  GPU
                </th>
                <th className="bars">Relative time</th>
                <th>Speedup</th>
                <th aria-label="View" />
              </tr>
            </thead>
            <tbody>
              {links.map((k) => {
                const { cpu: c, gpu: g } = sample(rows, k),
                  x = c.total!.median_ms!,
                  y = g.total!.median_ms!,
                  max = Math.max(x, y)
                return (
                  <tr key={k} onClick={() => go('benchmarks', { job: k })}>
                    <td>
                      <a href={'#/benchmarks?job=' + k}>{jobs[k]}</a>
                    </td>
                    <td>{c.size}</td>
                    <td>{fmt(x, 2)} ms</td>
                    <td>{fmt(y, 2)} ms</td>
                    <td className="bars">
                      <div style={{ width: (x / max) * 100 + '%' }} className="CPU" />
                      <div style={{ width: (y / max) * 100 + '%' }} className="GPU" />
                    </td>
                    <td className={x > y ? 'mint' : ''}>{fmt(speed(c, g), 2)}×</td>
                    <td>
                      <ChevronRight size={14} />
                    </td>
                  </tr>
                )
              })}
            </tbody>
          </table>
        </div>
      </section>
      <div className="split">
        <section className="pad">
          <div className="between">
            <h2>Execution paths</h2>
            <a href="#/architecture">Architecture ↗</a>
          </div>
          <p className="mt-3">
            One CLI dispatches seeded inputs to CPU workers or a profiled OpenCL queue. The serial
            CPU reference checks both paths.
          </p>
          <a className="textlink" href="#/lab">
            Open Simulation Lab <ArrowRight />
          </a>
        </section>
        <section className="pad">
          <h2>Verification</h2>
          <p className="mt-3">86 native tests · MSVC and GCC · ASan + UBSan</p>
          <a className="textlink" href={repo + '/actions'}>
            <GitBranch /> View CI runs
          </a>
        </section>
      </div>
      <p>
        Single Windows laptop · Release build {gpu.m.git_commit}. Speedup = fastest tested CPU
        median / GPU median, including input generation.{' '}
        <a href="#/docs?topic=method">Methodology</a>
      </p>
    </>
  )
}
