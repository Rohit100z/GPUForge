import { defineConfig } from 'vitest/config'
import react from '@vitejs/plugin-react'
import tailwind from '@tailwindcss/vite'
export default defineConfig({
  plugins: [
    react(),
    tailwind(),
    {
      name: 'deployment-preview',
      transformIndexHtml(html) {
        const domain = process.env.VERCEL_URL
        return domain && /^[a-z0-9.-]+$/i.test(domain)
          ? html.replace('content="/preview.png"', 'content="https://' + domain + '/preview.png"')
          : html
      },
    },
  ],
  build: {
    rolldownOptions: {
      output: {
        codeSplitting: {
          groups: [
            { name: 'render-engine', test: /node_modules[\\/]zrender/ },
            { name: 'react-runtime', test: /node_modules[\\/](react-dom|react|scheduler)[\\/]/ },
          ],
        },
      },
    },
  },
  test: { environment: 'jsdom', include: ['tests/**/*.test.ts*'] },
})
