import { useEffect, useState } from 'react'
import { motion, useReducedMotion } from 'motion/react'
import { Pause, Play, RotateCcw, StepForward, StepBack, ArrowRight } from 'lucide-react'
import { Button } from './Button'
import { Head, go, useForge } from './shared'
import { matrix, range, reduction, access } from './model'
const models = {
  tiling: 'GPU tiling',
  matrix: 'Matrix product',
  memory: 'Memory hierarchy',
  groups: 'Workgroups',
  reduction: 'Reduction',
  cache: 'CPU cache',
}
type Model = keyof typeof models
function Cells({
  title,
  values,
  n,
  active = () => false,
  pad = false,
}: {
  title: string
  values: (number | null)[]
  n: number
  active?: (i: number, j: number) => boolean
  pad?: boolean
}) {
  return (
    <div className="cells">
      <h3>{title}</h3>
      <div style={{ gridTemplateColumns: 'repeat(' + n + ', minmax(0, 1fr))' }}>
        {values.map((v, i) => (
          <div
            className={v === null ? 'empty' : active(Math.floor(i / n), i % n) ? 'active' : ''}
            key={i}
          >
            {v === null ? (pad ? '0' : '·') : v}
          </div>
        ))}
      </div>
    </div>
  )
}
function Product({ m }: { m: ReturnType<typeof matrix> }) {
  const { n, t, x, y, k, a, b, done } = m
  const block = (r: number, l: number) => r >= l && r < l + t
  const index = t === 1 ? k : Math.min(n - 1, k + Math.max(0, m.phase - 2))
  return (
    <>
      <div className="matrices">
        <Cells
          title="A · rows"
          n={n}
          values={range(n * n).map((i) => a(Math.floor(i / n), i % n))}
          active={(i, j) => !done && block(i, y) && block(j, k)}
        />
        <Cells
          title="B · columns"
          n={n}
          values={range(n * n).map((i) => b(Math.floor(i / n), i % n))}
          active={(i, j) => !done && block(i, k) && block(j, x)}
        />
        <Cells
          title="C · accumulator"
          n={n}
          values={m.output}
          active={(i, j) => block(i, y) && block(j, x)}
        />
      </div>
      {t > 1 && (
        <div className="locals">
          <Cells
            title="Local A"
            values={m.tile(true)}
            n={t}
            pad
            active={(_, j) => m.phase - 2 === j}
          />
          <Cells
            title="Local B"
            values={m.tile(false)}
            n={t}
            pad
            active={(i) => m.phase - 2 === i}
          />
          <p>
            Group {m.group} · {t * t} lanes. Each loads one A and one B value before the barrier.
            Hatched cells load zero. Padded lanes still reach both barriers.
          </p>
        </div>
      )}
      <div className="strip">
        <span>
          C[{y},{x}] = {m.output[y * n + x]}
        </span>
        {!done && (t === 1 || (m.phase >= 2 && m.phase < t + 2)) && (
          <span>
            {t === 1 ? 'Next' : 'Latest'} product ·{' '}
            {k + m.phase - 2 >= n ? '0 × 0' : a(y, index) + ' × ' + b(index, x)}
          </span>
        )}
        <span>
          {m.count} / {n ** 3} useful multiply-adds
        </span>
      </div>
      <p>
        Logical input loads for the complete model · naive {2 * n ** 3} · {t} × {t} grouping{' '}
        {2 * n * n * Math.ceil(n / t)} · {Number((n / Math.ceil(n / t)).toFixed(2))}× average reuse.
        Counts exclude padding, cache effects and stores. Tiles are intentionally smaller than
        native launch sizes.
      </p>
    </>
  )
}
const memory = [
  [
    'Host memory',
    'The CPU prepares inputs in system RAM. Integrated Intel Arc shares physical memory with the host.',
  ],
  [
    'Global buffers',
    'The queue orders logical writes. A discrete GPU may move bytes across a bus. A write event alone cannot establish physical traffic.',
  ],
  [
    'Compute unit',
    'The device assigns workgroups to execution resources. Cache behavior and residency depend on the device.',
  ],
  ['Workgroup', 'Work-items cooperate within one group. Barriers coordinate that group only.'],
  [
    'Local memory',
    'A group loads two shared tiles, waits at a barrier, and reuses values across many output elements.',
  ],
  [
    'Private storage',
    'Each work-item owns a partial sum. Compilers may use registers or spill values to other storage.',
  ],
  [
    'Readback',
    'Completed work-items store to global memory. A read command makes the output available to the host.',
  ],
]
function Player({ model }: { model: Model }) {
  const [n, setN] = useState(
    { tiling: 5, matrix: 3, groups: 21, reduction: 19, memory: 1, cache: 6 }[model],
  )
  const [group, setGroup] = useState(model === 'tiling' ? 2 : model === 'matrix' ? 1 : 4)
  const [order, setOrder] = useState('ijk')
  const [step, seek] = useState(0),
    [playing, play] = useState(false),
    [pace, setPace] = useState(1)
  const mat = model === 'matrix' || model === 'tiling',
    red = model === 'reduction',
    mem = model === 'memory',
    groups = model === 'groups',
    cache = model === 'cache'
  const m = matrix(mat ? n : 1, mat ? group : 1, step)
  const tree = red ? reduction(n, group) : [],
    stream = cache ? access(n, order) : []
  const last = mat
    ? m.length
    : red
      ? tree.length - 1
      : cache
        ? stream.length - 1
        : mem
          ? memory.length - 1
          : Math.ceil(n / group) * 3 - 1
  const action = mat
    ? m.action
    : red
      ? 'Pass ' + tree[step].pass + ' · ' + tree[step].action
      : mem
        ? memory[step][0]
        : cache
          ? 'B[' + stream[step].index + '] · ' + (stream[step].hit ? 'Hit' : 'Miss')
          : ['Load shared values', 'Local barrier', 'Commit outputs'][step % 3]
  const reduced = useReducedMotion()
  function move(next: number) {
    play(false)
    seek(next)
  }
  useEffect(() => {
    if (!playing) return
    const timer = setInterval(() => {
      if (step >= last) play(false)
      else seek(step + 1)
    }, 750 / pace)
    return () => clearInterval(timer)
  }, [playing, pace, last, step])
  const block = Math.floor(step / 3),
    local = range(group).map((i) => (i + block * group < n ? i + block * group + 1 : null))
  return (
    <section className="lab">
      <div className="toolbar">
        {!mem && (
          <label>
            {mat || cache ? 'Matrix side' : red ? 'Values' : 'Global items'}
            <select
              value={n}
              onChange={(e) => {
                move(0)
                setN(+e.target.value)
              }}
            >
              {range(groups || red ? 47 : 7).map((i) => (
                <option key={i}>{i + 2}</option>
              ))}
            </select>
          </label>
        )}
        {!mem && !cache && (
          <label>
            {mat ? 'Execution' : 'Local size'}
            <select
              value={group}
              onChange={(e) => {
                move(0)
                setGroup(+e.target.value)
              }}
            >
              {(mat ? [1, 2, 3, 4] : [2, 4, 8]).map((i) => (
                <option key={i} value={i}>
                  {mat ? (i === 1 ? 'Naive' : 'Tiled · ' + i + ' × ' + i) : i}
                </option>
              ))}
            </select>
          </label>
        )}
        {cache && (
          <label>
            Loop order
            <select
              value={order}
              onChange={(e) => {
                move(0)
                setOrder(e.target.value)
              }}
            >
              {['ijk', 'ikj', 'blocked'].map((s, i) => (
                <option key={s} value={s}>
                  {['i-j-k', 'i-k-j', 'Tiled i-k-j'][i]}
                </option>
              ))}
            </select>
          </label>
        )}
        <div className="toolbar ml-auto">
          <Button aria-label="Reset" size="icon" onClick={() => move(0)}>
            <RotateCcw />
          </Button>
          <Button aria-label="Back" size="icon" disabled={!step} onClick={() => move(step - 1)}>
            <StepBack />
          </Button>
          <Button
            variant="default"
            onClick={() => {
              if (step === last) seek(0)
              play(!playing)
            }}
          >
            {playing ? <Pause /> : <Play />}
            {playing ? 'Pause' : 'Play'}
          </Button>
          <Button
            aria-label="Step"
            disabled={step === last}
            size="icon"
            onClick={() => move(step + 1)}
          >
            <StepForward />
          </Button>
          <select aria-label="Speed" value={pace} onChange={(e) => setPace(+e.target.value)}>
            {[0.5, 1, 2, 4].map((x) => (
              <option key={x} value={x}>
                {x}×
              </option>
            ))}
          </select>
        </div>
      </div>
      <div className="between">
        <code className="mint">{action}</code>
        <code>
          {step + 1} / {last + 1}
        </code>
      </div>
      <input
        aria-label="Stage"
        className="w-full"
        type="range"
        value={step}
        max={last}
        onChange={(e) => move(+e.target.value)}
      />
      {mat && <Product m={m} />}
      {mem && (
        <>
          <div className="memory">
            {memory.map(([name], i) => (
              <button key={name} aria-pressed={step === i} onClick={() => move(i)}>
                <code>0{i + 1}</code>
                {name}
                {i === step && <motion.span layoutId="memory" className="dot" />}
                {i < 6 && <ArrowRight size={14} />}
              </button>
            ))}
          </div>
          <p>{memory[step][1]}</p>
          <p>
            Logical stages only. Vendor memory organizations, caches and scheduling policies vary.
          </p>
        </>
      )}
      {red && (
        <>
          <motion.div
            key={step}
            initial={{ opacity: 0.6 }}
            animate={{ opacity: 1 }}
            className="group-grid"
          >
            {range(Math.ceil(tree[step].values.length / group)).map((i) => (
              <Cells
                key={i}
                title={'Group ' + i}
                n={group}
                values={tree[step].values.slice(i * group, (i + 1) * group)}
                active={() => true}
              />
            ))}
          </motion.div>
          <p>
            {tree[step].ops} additions including padding · serial reference {n - 1} additions ·
            expected sum {range(n).reduce((s, i) => s + (i % 7) + 1, 0)}. Each stage pairs lanes at
            half the current stride. Dots are retired lanes. Lane zero carries each subtotal into
            the next pass.
          </p>
        </>
      )}
      {groups && (
        <>
          <div className="group-grid">
            {range(Math.ceil(n / group)).map((g) => (
              <Cells
                key={g}
                title={'Group ' + g}
                n={group}
                values={range(group).map((i) => (i + g * group < n ? g * group + i : null))}
                active={() => g === block}
              />
            ))}
          </div>
          <div className="locals">
            <Cells title={'Local indices · group ' + block} values={range(group)} n={group} />
            <Cells
              title="Shared values"
              values={local}
              n={group}
              pad
              active={() => step % 3 !== 0}
            />
          </div>
          <p>
            Global ID = group × {group} + local ID. Each lane shares ID + 1 or zero outside the
            logical range. All lanes reach the barrier. This model visits one group at a time for
            clarity and makes no prediction about hardware scheduling.
          </p>
        </>
      )}
      {cache && (
        <>
          <div className="locals">
            <Cells
              title="B · row-major address"
              n={n}
              values={range(n * n)}
              active={(i, j) => i * n + j === stream[step].index}
            />
            <div>
              <h2>{stream[step].misses} model misses</h2>
              <p>Resident lines, newest first</p>
              {stream[step].cache.map((x) => (
                <code className="block mint" key={x}>
                  B[{4 * x} … {4 * x + 3}]
                </code>
              ))}
            </div>
          </div>
          <p>
            Two fully associative lines of four floats, least recently used eviction. Count B reads
            only. The j inner loop streams adjacent columns, whereas k strides across rows. The
            tiled loop visits 2 × 2 blocks. These are simulated misses, not performance counters.
          </p>
        </>
      )}
      {reduced && <small>Reduced motion enabled · use step controls for manual playback.</small>}
    </section>
  )
}
export default function Lab() {
  const { query } = useForge()
  const model = Object.hasOwn(models, query.model) ? (query.model as Model) : 'tiling'
  return (
    <>
      <Head
        title="Simulation Lab"
        description="Illustrative execution models · no hardware measurements or live GPU execution."
      />
      <div className="tabs">
        {Object.entries(models).map(([k, v]) => (
          <button key={k} aria-pressed={model === k} onClick={() => go('lab', { model: k })}>
            {v}
          </button>
        ))}
      </div>
      <motion.div key={model} initial={{ opacity: 0.65 }} animate={{ opacity: 1 }}>
        <Player model={model} />
      </motion.div>
    </>
  )
}
