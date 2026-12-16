import { useEffect, useRef } from 'react'
import { init, use as register } from 'echarts/core'
import { BarChart, LineChart } from 'echarts/charts'
import { CanvasRenderer } from 'echarts/renderers'
import {
  GridComponent,
  TooltipComponent,
  LegendComponent,
  DataZoomComponent,
} from 'echarts/components'
import { useReducedMotion } from 'motion/react'
register([
  BarChart,
  LineChart,
  CanvasRenderer,
  GridComponent,
  TooltipComponent,
  LegendComponent,
  DataZoomComponent,
])
type Series = { name: string; data: (number | null)[]; color?: string }
export default function Chart({
  labels,
  series,
  unit,
  log = false,
  line = false,
  stack = false,
}: {
  labels: string[]
  series: Series[]
  unit: string
  log?: boolean
  line?: boolean
  stack?: boolean
}) {
  const node = useRef<HTMLDivElement>(null),
    reduced = useReducedMotion()
  useEffect(() => {
    const el = node.current!,
      chart = init(el, 'dark', { renderer: 'canvas' })
    const count = el.clientWidth < 520 ? 4 : el.clientWidth < 850 ? 8 : 11
    const zoom = labels.length > count
    chart.setOption({
      backgroundColor: 'transparent',
      animation: !reduced,
      animationDuration: 200,
      animationDurationUpdate: 180,
      textStyle: { fontFamily: 'Inter', fontSize: 11 },
      color: ['#8493ac', '#76bba0', '#dcb479', '#87aeca', '#d4887f'],
      grid: { left: 10, right: 18, top: 49, bottom: zoom ? 65 : 14, containLabel: true },
      legend: {
        top: 3,
        textStyle: { color: '#bfc5c9', fontSize: 11 },
        type: 'scroll',
        icon: 'roundRect',
        itemHeight: 8,
        itemWidth: 12,
      },
      tooltip: {
        trigger: 'axis',
        renderMode: 'richText',
        confine: true,
        valueFormatter: (n: number | null) =>
          n == null ? '—' : Number(n.toPrecision(5)) + ' ' + unit,
      },
      xAxis: {
        type: 'category',
        data: labels,
        axisLabel: {
          color: '#aeb4bc',
          fontSize: 10,
          hideOverlap: true,
          width: 98,
          overflow: 'truncate',
        },
        axisLine: { lineStyle: { color: '#414449' } },
      },
      yAxis: {
        type: log ? 'log' : 'value',
        name: unit,
        nameGap: 11,
        axisLabel: { fontFamily: 'Jet', color: '#a0a6ae', fontSize: 10 },
        splitLine: { lineStyle: { color: '#303237', type: 'dashed' } },
      },
      dataZoom: zoom
        ? [
            { type: 'inside', start: 0, end: Math.min(100, (count * 100) / labels.length) },
            {
              type: 'slider',
              height: 18,
              bottom: 9,
              borderColor: '#414449',
              fillerColor: '#76bba027',
              showDataShadow: false,
            },
          ]
        : [],
      series: series.map((s) => ({
        type: line ? 'line' : 'bar',
        barMaxWidth: 60,
        stack: stack ? 'operation' : undefined,
        name: s.name,
        data: s.data,
        connectNulls: false,
        color: s.color,
        symbolSize: 7,
        emphasis: { focus: 'series' },
        itemStyle: { borderRadius: 2 },
      })),
    })
    const observer = new ResizeObserver(() => chart.resize())
    observer.observe(el)
    return () => {
      observer.disconnect()
      chart.dispose()
    }
  }, [labels, series, unit, log, reduced, line, stack])
  return (
    <div
      className="chart"
      role="img"
      aria-label={series
        .map(
          (s) =>
            s.name +
            ' (' +
            unit +
            ') ' +
            s.data.flatMap((v, i) => (v == null ? [] : [labels[i] + ' ' + v])).join(', '),
        )
        .join('; ')}
      ref={node}
    />
  )
}
