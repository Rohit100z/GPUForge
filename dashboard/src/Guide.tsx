import { useForge, file, Head, Facts, repo, revision, External, Code, sample, go } from './shared'
import { Die } from './Overview'
const release = repo + '/releases/download/v1.0.0/GPUForge-1.0.0-'
const topics = [
  [
    'overview',
    'Project overview',
    'GPUForge is a C++17 CPU and OpenCL benchmark engine. This static viewer explores recorded results. It runs no native GPU code.',
    'gpuforge list-workloads',
  ],
  [
    'install',
    'Installation',
    'Install CMake 3.20+, Ninja and a C++17 compiler. Use a Visual Studio x64 developer shell on Windows or GCC on Linux.',
    'git clone ' + repo + '.git\ncd GPUForge\ngit checkout ' + revision,
  ],
  [
    'build',
    'Build from source',
    'Configure and compile a Release tree. Add .exe to the binary on Windows.',
    'cmake --preset release\ncmake --build --preset release --parallel 4',
  ],
  [
    'cpu',
    'CPU-only execution',
    'Disable OpenCL discovery at configure time. A CPU benchmark requires no GPU driver.',
    'cmake -S . -B build/cpu -G Ninja -DCMAKE_BUILD_TYPE=Release -DGPUFORGE_ENABLE_OPENCL=OFF\ncmake --build build/cpu\n./build/cpu/gpuforge benchmark --workload sum --size 1048583 --threads 4',
  ],
  [
    'gpu',
    'OpenCL setup',
    'Install a compatible vendor GPU driver with an OpenCL ICD loader. Verify the detected platform before running GPU benchmarks.',
    'gpuforge info\ngpuforge list-backends',
  ],
  [
    'cli',
    'CLI and exports',
    'Write native CSV and JSON reports. Import either form locally using the upload button. Dashboard view exports are for analysis only.',
    'gpuforge benchmark --workload sobel --rows 513 --cols 769 --backend opencl --threads 4 --format both --output sobel',
  ],
  [
    'method',
    'Benchmark methodology',
    'Use a Release build and identical inputs. CPU computation includes output allocation. GPU kernels use START to END events. Totals include regeneration and execution. Phase 4 transfer selectors measured queue delay. Superseded Phase 5 runs were replaced. Rates use means. Overview speedup compares matching total medians.',
    'gpuforge benchmark --workload matmul --algorithm all --threads 4 --tile-size 16 --size 512 --warmups 1 --repetitions 5',
  ],
  [
    'accuracy',
    'Numerical validation',
    'Shapes must match and values must be finite. Every element must pass the combined threshold. Tiled outputs are checked against naive CPU and GPU results.',
    'abs(actual - reference) <= abs_tol + rel_tol * abs(reference)',
  ],
  [
    'tuning',
    'GPU optimization',
    'Groups cooperatively stage blocks, pad edges and synchronize before consuming and replacing shared values. Tune among supported tiles by median kernel time.',
    'gpuforge benchmark --workload matmul --backend opencl --algorithm opencl-tiled --size 512 --tune-workgroup',
  ],
  [
    'architecture',
    'Architecture',
    'The CLI validates options and dispatches work to separate CPU and OpenCL paths. Both feed validation, statistics and versioned exports.',
    'gpuforge --help',
  ],
  [
    'qa',
    'Software quality',
    'Windows and Linux CI run Debug and Release with OpenCL on and off. Additional jobs check static analysis, formatting, sanitizers and production artifacts. GPU tests skip explicitly on hosts without hardware.',
    'ctest --preset release --output-on-failure --no-tests=error',
  ],
  [
    'limits',
    'Known limitations',
    'The measured platform is one Intel laptop. No AMD or NVIDIA validation is claimed. Browser models illustrate algorithms and cannot predict physical timings.',
    'gpuforge --version',
  ],
]
export default function Guide() {
  const { rows, query } = useForge(),
    r = sample(rows, 'matmul').gpu,
    g = r.g!,
    m = r.m
  if (query.page === 'hardware')
    return (
      <>
        <Head title="Hardware" description="Recorded test environment · Phase 6, Windows Release" />
        <div className="split">
          <section className="pad stack">
            <h2>{g.device_name}</h2>
            <Facts
              items={{
                Runtime: g.device_version,
                Driver: g.driver_version,
                'Reported compute units': '128 *',
                'Global memory': g.global_memory_bytes.toLocaleString() + ' B',
                'Max allocation': g.maximum_allocation_bytes.toLocaleString() + ' B',
                'Workgroup-local': g.local_memory_bytes + ' B',
                'Max workgroup': g.device_max_work_group_size,
              }}
            />
            <External url={file('docs/OPENCL.md')}>* Device enumeration log</External>
          </section>
          <section className="pad stack">
            <Die />
            <h2>{m.cpu_model}</h2>
            <Facts
              items={{
                Threads: m.logical_cpu_count,
                OS: m.operating_system,
                Compiler: m.compiler + ' ' + m.compiler_version,
                Build: m.build_configuration,
                Commit: m.git_commit,
                Timestamp: m.timestamp_utc,
              }}
            />
          </section>
        </div>
        <p>
          Intel Arc integrated graphics shares physical system memory. OpenCL buffers and command
          synchronization still have costs. Device limits describe capabilities, not measured
          utilization. CPU-only tests on other hosts do not verify other vendors’ GPUs.
        </p>
        <External url={file('benchmarks/data/' + r.source)}>Hardware source record</External>
      </>
    )
  if (query.page === 'downloads')
    return (
      <>
        <Head
          title="Downloads"
          description="GPUForge v1.0.0 packages and verified benchmark sources."
        />
        <section className="pad stack">
          <h2>Native CLI · Windows x64 and Linux x64</h2>
          <p>Verify the archive against its SHA256 file before extracting it.</p>
          {[
            ['Windows x64', 'Windows-AMD64.zip', 'ZIP'],
            ['Linux x64', 'Linux-x86_64.tar.gz', 'TAR.GZ'],
          ].map(([platform, filename, format]) => (
            <div key={platform} className="stack">
              <External url={release + filename}>{platform} · {format}</External>
              <External url={release + filename + '.sha256'}>{platform} · SHA256</External>
            </div>
          ))}
          <External url={repo + '/releases/tag/v1.0.0'}>Release notes · v1.0.0</External>
          <External url={file('docs/USAGE.md')}>Verification and installation</External>
          <h2>Build from source</h2>
          <Code
            value={
              topics[1][3] +
              '\n' +
              topics[2][3] +
              '\ncpack --config build/release/CPackConfig.cmake'
            }
          />
          <External url={repo + '/actions'}>CI and package artifacts</External>
        </section>
        <section className="pad stack">
          <h2>Measurements and source</h2>
          <a download href="/manifest.json">
            Download normalized manifest · JSON ↓
          </a>
          <External url={repo + '/tree/' + revision + '/benchmarks/data'}>
            Original CSV and JSON reports
          </External>
          <External url={file('LICENSE')}>MIT license</External>
          <External url={repo}>Source repository</External>
        </section>
      </>
    )
  const [key, title, description, example] = topics.find((t) => t[0] === query.topic) ?? topics[0]
  return (
    <>
      <Head
        title="Documentation"
        description="Native setup, CLI reference and measurement boundaries."
      />
      <div className="guide">
        <div className="stack">
          {topics.map((t) => (
            <button
              key={t[0]}
              aria-pressed={key === t[0]}
              onClick={() => go('docs', { topic: t[0] })}
            >
              {t[1]}
            </button>
          ))}
        </div>
        <section className="pad stack">
          <h2>{title}</h2>
          <p>{description}</p>
          <Code value={example} />
          <h3>Repository guides</h3>
          {['BUILDING', 'ARCHITECTURE', 'WORKLOADS', 'OPENCL', 'BENCHMARKING', 'DASHBOARD'].map(
            (s) => (
              <External key={s} url={file('docs/' + s + '.md')}>
                {s}.md
              </External>
            ),
          )}
        </section>
      </div>
    </>
  )
}
