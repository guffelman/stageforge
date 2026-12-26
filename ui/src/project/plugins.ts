import type {ListedScript, Plugin, PluginAbout} from "../state/protocol";

export const PLUGINS_TAB = "plugins";
const SYSTEM = "system";

export const pluginPlace = (name: string) => `${PLUGINS_TAB}/${name}`;
const folderOf = (plugin: string) => `plugins/${plugin}`;

export const systemOf = (scripts: ListedScript[], plugin: string) =>
  scripts.find(({stage, name}) => stage === folderOf(plugin) && name === SYSTEM);

export const behaviorsOf = (scripts: ListedScript[], plugin: string) =>
  scripts.filter(({stage, name}) => stage === folderOf(plugin) && name !== SYSTEM);

export const isBuiltIn = (about: PluginAbout[], stage: string) =>
  about.some(({name, builtIn}) => builtIn && stage === folderOf(name));

export const allBehaviors = (scripts: ListedScript[], plugins: Plugin[]) =>
  plugins.filter(({on}) => on).flatMap(({name}) => behaviorsOf(scripts, name).map((script) => ({plugin: name, script})));

export const behaviorKey = (plugin: string, script: string) => `${plugin}/${script}`;

export function placeOfScript(script: string, stage: string) {
  const [plugin, name] = script.split("/");
  return name === undefined ? {stage, name: script} : {stage: folderOf(plugin), name};
}
