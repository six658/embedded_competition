import { defineConfig } from 'vite'
import uni from '@dcloudio/vite-plugin-uni'

const isH5 = process.env.UNI_PLATFORM === 'h5'

// https://vitejs.dev/config/
export default defineConfig({
  plugins: [
    uni()
  ],
  server: {
    host: 'localhost',
    port: 5173,
    proxy: {
      '/api': {
        target: 'https://jpmtctxgjgea.sealoshzh.site/',
        changeOrigin: true,
      },
    }
  }
})
