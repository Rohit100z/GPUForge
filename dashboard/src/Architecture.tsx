import { ReactFlow, Background, Controls, Position, type Node, type Edge } from '@xyflow/react'
import '@xyflow/react/dist/style.css'
import { useState } from 'react'
import { useReducedMotion } from 'motion/react'
import { Head, file, External } from './shared'
import { Button } from './Button'
const cli = 'src/core/application.cpp',
  bench = 'src/benchmark/benchmark.cpp',
  gpu = 'src/gpu/opencl_backend.cpp'
const nodespec: [string, string, string, number, number][] = [
  ['CLI', 'Reads argv and returns an explicit process exit code.', 'src/main.cpp', 0, 0],
  [
    'Configuration parser',
    'Validates workload shape, backend, repetitions and output options.',
    cli,
    1,
    0,
  ],
  [
    'Benchmark manager',
    'Creates seeded inputs and independent references, then schedules warmups and samples.',
    bench,
    2,
    0,
  ],
  [
    'Execution backend',
    'Selects a CPU strategy or OpenCL without substituting CPU work for an unavailable GPU.',
    bench,
    3,
    0,
  ],
  [
    'CPU engine',
    'Runs contiguous ranges on the host with optional parallel execution.',
    'src/cpu/workload.cpp',
    3,
    1,
  ],
  ['OpenCL runtime', 'Dynamically loads the ICD and enumerates GPU devices.', gpu, 0, 1],
  ['Context & queue', 'Owns the context and profiling-enabled command queue.', gpu, 0, 2],
  ['Buffer management', 'Manages input writes, output allocation and result readback.', gpu, 1, 2],
  [
    'Kernel execution',
    'Dispatches work-items and workgroups for the selected kernel.',
    'kernels/opencl/workloads.cl',
    2,
    2,
  ],
  ['Event profiling', 'Reads completed command timestamps. Sums all reduction passes.', gpu, 2, 3],
  [
    'Numerical validation',
    'Checks each candidate against its CPU reference before accepting performance metrics.',
    'src/benchmark/numerical_validation.cpp',
    3,
    3,
  ],
  [
    'CSV / JSON export',
    'Serializes versioned metadata, validation, timings and metrics.',
    'src/benchmark/result_export.cpp',
    3,
    4,
  ],
  [
    'Python plots',
    'Reads validated reports and produces static comparison figures.',
    'benchmarks/scripts/plot_results.py',
    2,
    5,
  ],
  [
    'Web dashboard',
    'Validates source pairs, generates a static manifest and explores results locally.',
    'dashboard/scripts/data.ts',
    4,
    5,
  ],
]
const paths = [
  [0, 1, 2, 3, 4, 10, 11, 12],
  [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13],
]
export default function Architecture() {
  const [path, select] = useState(1),
    [node, set] = useState(3),
    [anim, toggle] = useState(true)
  const reduced = useReducedMotion()
  const active = [...paths[path], 12, 13]
  const nodes: Node[] = nodespec.map(([label, , , x, y], i) => ({
    id: String(i),
    data: { label },
    position: { x: x * 205, y: y * 105 },
    className: (active.includes(i) ? 'inpath ' : '') + (node === i ? 'picked' : ''),
    sourcePosition: i < 3 || i === 6 || i === 7 || i === 9 ? Position.Right : Position.Bottom,
    targetPosition: (i > 0 && i <= 3) || i === 7 || i === 8 ? Position.Left : Position.Top,
  }))
  const edges: Edge[] = []
  paths.forEach((route) =>
    route.slice(1).forEach((to, i) => {
      const from = route[i],
        id = from + '-' + to
      if (edges.some((e) => e.id === id)) return
      const lit = active.includes(from) && active.includes(to)
      edges.push({
        id,
        source: String(from),
        target: String(to),
        type: 'smoothstep',
        animated: !!(lit && anim && !reduced),
        style: { stroke: lit ? '#76bba0' : '#51555b', strokeWidth: 1.7 },
      })
    }),
  )
  return (
    <>
      <Head
        title="Architecture"
        description="Conceptual data paths · select a stage to inspect its source."
      >
        <div className="tabs">
          {['CPU', 'GPU'].map((s, i) => (
            <button
              key={s}
              aria-pressed={path === i}
              onClick={() => {
                select(i)
                set(i ? 5 : 4)
              }}
            >
              {s}
            </button>
          ))}
          {!reduced && (
            <Button onClick={() => toggle(!anim)}>{anim ? 'Pause flow' : 'Animate flow'}</Button>
          )}
        </div>
      </Head>
      <section className="flow">
        <ReactFlow
          nodes={nodes}
          edges={edges}
          onNodeClick={(_, n) => set(+n.id)}
          colorMode="dark"
          fitView
          minZoom={0.2}
          nodesDraggable={false}
          nodesConnectable={false}
          elementsSelectable={true}
        >
          <Background color="#3d4244" />
          <Controls showInteractive={false} />
        </ReactFlow>
      </section>
      <section className="pad stack">
        <div className="between">
          <select
            value={node}
            aria-label="Architecture stage"
            onChange={(e) => set(+e.target.value)}
          >
            {nodespec.map(([s], i) => (
              <option key={s} value={i}>
                {s}
              </option>
            ))}
          </select>
          <External url={file(nodespec[node][2])}>View source</External>
        </div>
        <p>{nodespec[node][1]}</p>
      </section>
    </>
  )
}
