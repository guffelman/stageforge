import {useSyncExternalStore} from "react";

import {allPanels, type Area, AREAS, type Arrangement, DRAWER, homeOf, type Layout, type Side, standardLayout, type WorkspaceKey} from "./workspaces";

export const STANDARD = "Standard";
const STORED = "stageforge.layouts";
const CAME_LATER = ["map", "catalogue", "layers", "markers"];

interface Kept {
  workspace: WorkspaceKey;
  name: string;
  layout: Layout;
  saved: Record<string, Layout>;
  drafts: Record<string, Layout>;
  known: string[];
}

interface State extends Kept {
  visits: Partial<Record<WorkspaceKey, string>>;
  drawer: string | null;
  finding: boolean;
}

const areaOf = ({areas}: Arrangement, panel: string) => AREAS.find((area) => areas[area].includes(panel));

function withNew(layout: Layout, known: ReadonlySet<string>): Layout {
  const out = JSON.parse(JSON.stringify(layout)) as Layout;
  for (const [key, {areas}] of Object.entries(standardLayout()) as [WorkspaceKey, Arrangement][]) {
    for (const area of AREAS) {
      areas[area].forEach((panel, at) => {
        if (!known.has(panel) && areaOf(out[key], panel) === undefined) out[key].areas[area].splice(at, 0, panel);
      });
    }
  }
  return out;
}

function readKept(): Kept {
  const text = localStorage.getItem(STORED);
  if (text === null) return {workspace: "mod", name: STANDARD, layout: standardLayout(), saved: {}, drafts: {}, known: allPanels};
  const kept = JSON.parse(text) as Omit<Kept, "known"> & Partial<Kept>;
  const known = new Set(kept.known ?? allPanels.filter((panel) => !CAME_LATER.includes(panel)));
  const all = (layouts: Record<string, Layout>) => Object.fromEntries(Object.entries(layouts).map(([name, layout]) => [name, withNew(layout, known)]));
  return {...kept, layout: withNew(kept.layout, known), saved: all(kept.saved), drafts: all(kept.drafts), known: allPanels};
}

let state: State = {...readKept(), visits: {}, drawer: null, finding: false};
const listeners = new Set<() => void>();

function subscribe(listener: () => void) {
  listeners.add(listener);
  return () => {
    listeners.delete(listener);
  };
}

function change(next: Partial<State>) {
  state = {...state, ...next};
  const {workspace, name, layout, saved, drafts, known} = state;
  localStorage.setItem(STORED, JSON.stringify({workspace, name, layout, saved, drafts, known}));
  for (const listener of listeners) listener();
}

export const useLayouts = () => useSyncExternalStore(subscribe, () => state);

const savedLayout = (name: string) => state.saved[name] ?? standardLayout();

function arrange(workspace: WorkspaceKey, next: Partial<Arrangement>) {
  change({layout: {...state.layout, [workspace]: {...state.layout[workspace], ...next}}});
}

function visit(workspace: WorkspaceKey, panel?: string) {
  change({visits: {...state.visits, [workspace]: panel}});
}

function openIn(workspace: WorkspaceKey, area: Area, panel: string) {
  arrange(workspace, {open: {...state.layout[workspace].open, [area]: panel}});
  if (area === "bottom") visit(workspace);
}

export function openPanel(panel: string) {
  if (DRAWER.includes(panel)) return change({drawer: panel});
  const here = areaOf(state.layout[state.workspace], panel);
  if (here === undefined && state.workspace === "mod") change({workspace: homeOf(panel)});
  const area = areaOf(state.layout[state.workspace], panel);
  if (area === undefined) visit(state.workspace, panel);
  else openIn(state.workspace, area, panel);
}

export function revealPanel(panel: string) {
  const area = areaOf(state.layout[state.workspace], panel);
  if (area !== undefined) openIn(state.workspace, area, panel);
}

export const workspaceNow = () => state.workspace;
export const openWorkspace = (workspace: WorkspaceKey) => change({workspace});
export const leaveVisit = () => visit(state.workspace);
export const turnDrawer = (panel: string) => change({drawer: state.drawer === panel ? null : panel});
export const setFinding = (finding: boolean) => change({finding});

export function resizeSide(side: Side, size: number) {
  arrange(state.workspace, {sizes: {...state.layout[state.workspace].sizes, [side]: size}});
}

function without(areas: Arrangement["areas"], panel: string): Arrangement["areas"] {
  const rest = (area: Area) => areas[area].filter((each) => each !== panel);
  return {left: rest("left"), center: rest("center"), right: rest("right"), bottom: rest("bottom")};
}

export function movePanel(panel: string, to: Area, before?: string) {
  const {areas, open} = state.layout[state.workspace];
  const next = without(areas, panel);
  const at = next[to].findIndex((each) => each === before);
  next[to].splice(at < 0 ? next[to].length : at, 0, panel);
  arrange(state.workspace, {areas: next, open: {...open, [to]: panel}});
  if (to === "bottom" || state.visits[state.workspace] === panel) leaveVisit();
}

export function closePanel(panel: string) {
  arrange(state.workspace, {areas: without(state.layout[state.workspace].areas, panel)});
}

function dropped(layouts: Record<string, Layout>, name: string): Record<string, Layout> {
  const {[name]: _, ...rest} = layouts;
  return rest;
}

const shapeOf = (layout: Layout) => JSON.stringify(Object.values(layout).map(({areas, sizes}) => [areas, sizes]));
export const isChanged = () => shapeOf(state.layout) !== shapeOf(savedLayout(state.name));

export function saveLayout(name: string) {
  change({name, saved: {...state.saved, [name]: state.layout}, drafts: dropped(state.drafts, state.name)});
}

export function switchLayout(name: string) {
  const drafts = {...state.drafts, [state.name]: state.layout};
  change({name, drafts, layout: drafts[name] ?? savedLayout(name)});
}

export function deleteLayout() {
  const {name, saved, drafts} = state;
  change({name: STANDARD, saved: dropped(saved, name), drafts: dropped(drafts, name), layout: drafts[STANDARD] ?? standardLayout()});
}

export const resetWorkspace = () => arrange(state.workspace, savedLayout(state.name)[state.workspace]);
export const resetLayout = () => change({layout: savedLayout(state.name), visits: {}});
