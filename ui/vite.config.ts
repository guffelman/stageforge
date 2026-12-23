import {defineConfig} from "vite";
import creact from "vite-plugin-creact";

export default defineConfig({
  plugins: [creact({viewportWidth: 1440, viewportHeight: 900})],
  build: {rollupOptions: {input: "src/main.tsx"}, emptyOutDir: false},
});
