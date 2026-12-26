import {readFileSync} from "node:fs";
import {defineConfig} from "vite";
import creact from "vite-plugin-creact";

const {paths} = JSON.parse(readFileSync("luauflow.json", "utf8")).compilerOptions;
const luauflow = Object.entries<string[]>(paths)
  .filter(([name]) => name.startsWith("luauflow/"))
  .map(([name, [place]]) => ({find: new RegExp(`^${name.replace("*", "(.*)")}$`), replacement: place!.replace("*", "$1")}));

export default defineConfig({
  plugins: [creact({viewportWidth: 1440, viewportHeight: 900})],
  resolve: {alias: luauflow, dedupe: ["@getcreact/creact", "react"]},
  build: {rollupOptions: {input: "src/main.tsx"}, emptyOutDir: false},
});
