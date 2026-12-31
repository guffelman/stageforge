import type {IconName} from "../controls/Icon";

export const AREAS = ["left", "center", "right", "bottom"] as const;
export type Area = (typeof AREAS)[number];
export type Side = Exclude<Area, "center">;
export type WorkspaceKey = "mod" | "world" | "story" | "content" | "code";

export interface Arrangement {
  areas: Record<Area, string[]>;
  open: Partial<Record<Area, string>>;
  sizes: Record<Side, number>;
}
export type Layout = Record<WorkspaceKey, Arrangement>;

export const WORKSPACES: {key: WorkspaceKey; title: string; icon: IconName}[] = [
  {key: "mod", title: "Mod", icon: "project"},
  {key: "world", title: "World", icon: "stage"},
  {key: "story", title: "Story", icon: "talk"},
  {key: "content", title: "Content", icon: "item"},
  {key: "code", title: "Code", icon: "script"},
];
export const DRAWER = ["problems", "console"];
export const SEARCH = "search";

const HOMES: Record<WorkspaceKey, string[]> = {
  mod: ["overview", "versions", "plugins", "settings", "guide"],
  world: ["scene", "changes", "view", "inspector", "link", "layers", "markers", "map", "catalogue", "assets", "buildings", "props"],
  story: ["people", "talks", "cutscenes", "missions", "story"],
  content: ["items", "moves", "effects", "sound", "menu"],
  code: ["script", "tests", "profiler"],
};
const HOME_OF = new Map(WORKSPACES.flatMap(({key}) => HOMES[key].map((panel) => [panel, key] as const)));

export const allPanels = Object.values(HOMES).flat();
export const panelsOf = (workspace: WorkspaceKey) => HOMES[workspace];
export const homeOf = (panel: string): WorkspaceKey => HOME_OF.get(panel) ?? "world";

export function panelOf(place: string): string {
  const [first = ""] = place.split("/");
  return HOME_OF.has(first) || DRAWER.includes(first) ? first : "assets";
}

function arrange(areas: Partial<Record<Area, string[]>>, sizes: Partial<Record<Side, number>> = {}): Arrangement {
  return {
    areas: {left: [], center: [], right: [], bottom: [], ...areas},
    open: {},
    sizes: {left: 290, right: 320, bottom: 290, ...sizes},
  };
}

export const standardLayout = (): Layout => ({
  mod: arrange({center: ["overview", "versions", "plugins", "settings"], right: ["guide"]}, {right: 460}),
  world: arrange({left: ["scene", "layers", "markers", "changes"], center: ["view"], right: ["inspector", "link"], bottom: ["map", "catalogue", "assets", "buildings", "props"]}),
  story: arrange({center: ["people", "talks", "cutscenes", "missions", "story"], right: ["view"]}, {right: 440}),
  content: arrange({center: ["items", "moves", "effects", "sound", "menu"], right: ["view"]}, {right: 520}),
  code: arrange({center: ["script"], right: ["guide"], bottom: ["tests", "profiler"]}, {right: 460, bottom: 240}),
});
