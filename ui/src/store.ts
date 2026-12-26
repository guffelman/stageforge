import {useBridge, useBridgeEvent} from "@getcreact/creact";
import {useCallback, useEffect, useSyncExternalStore} from "react";

import {addLines, type ShownLine} from "./log";
import {addProfile} from "./profile";
import type {
  Actor,
  Arrival,
  CastMember,
  Clips,
  Command,
  Cutscene,
  EditorState,
  Event,
  GameFile,
  GameFlags,
  ListedObject,
  Live,
  LiveFields,
  LiveScript,
  Menu,
  Message,
  ModelDetails,
  Mission,
  ModClash,
  ModItem,
  ModMenu,
  OpenScript,
  OpenSound,
  OptionGroup,
  Piece,
  OtherMods,
  OwnEffect,
  Plugin,
  PluginAbout, PluginTool,
  Play,
  PlayerStatus,
  Preview,
  Project,
  ProjectFiles,
  Question,
  RecentProject,
  Saves,
  ScriptHint,
  ScriptProblem,
  Shortcut,
  Send,
  Talk,
  Profile,
  SuiteTest,
  TestRun,
  Water,
} from "./protocol";

interface Picking {
  owner: number;
  name: string;
  command: (picked: ListedObject) => Command;
}

interface Latest {
  actors: {actors: Actor[]};
  arrivals: Record<string, Arrival[]>;
  clips: Clips;
  fields: {fields: LiveFields | null};
  liveScripts: {id: number; scripts: LiveScript[]};
  tests: {run: TestRun | null};
  suite: {running: boolean; tests: SuiteTest[]};
  profiles: Profile[];
  scriptProblems: {problems: ScriptProblem[]};
  scriptHints: {hints: ScriptHint[]};
  files: ProjectFiles;
  folder: string;
  flags: {flags: GameFlags | null};
  heard: {at: number | null};
  live: Live;
  loading: {active: boolean};
  log: ShownLine[];
  menus: {menus: Menu[]};
  shortcuts: {shortcuts: Shortcut[]};
  message: Message | null;
  model: {model: ModelDetails | null; changed: string[]};
  models: {files: GameFile[]};
  options: {groups: OptionGroup[]};
  picking: Picking | null;
  pieces: {pieces: Piece[]};
  place: string;
  play: Play;
  player: {status: PlayerStatus | null};
  project: Project;
  question: Question | null;
  recent: {projects: RecentProject[] | null; first: boolean};
  saves: Saves;
  otherMods: OtherMods;
  savesShown: boolean;
  scene: {stage: string; objects: ListedObject[]};
  script: {script: OpenScript | null};
  sound: {sound: OpenSound | null; changed: string[]};
  sounds: {names: string[]};
  stages: {names: string[]; own: string[]};
  state: EditorState;
  talks: {talks: Talk[]; problem: string};
  menu: {menu: ModMenu};
  items: {items: ModItem[]};
  missions: {missions: Mission[]};
  effects: {effects: OwnEffect[]};
  plugins: {plugins: Plugin[]; about: PluginAbout[]; tools: PluginTool[]};
  clashes: {clashes: ModClash[]};
  waters: {waters: Water[]};
  cutscenes: {cutscenes: Cutscene[]};
  cast: {members: CastMember[]};
  preview: Preview;
}
type Topic = keyof Latest;

let latest: Latest = {
  actors: {actors: []},
  arrivals: {},
  clips: {clips: [], playing: null, default: null, changed: false, motions: [], motion: ""},
  fields: {fields: null},
  liveScripts: {id: 0, scripts: []},
  tests: {run: null},
  suite: {running: false, tests: []},
  profiles: [],
  scriptProblems: {problems: []},
  scriptHints: {hints: []},
  files: {folders: [], assets: [], scripts: [], shaders: [], packs: [], prefabs: []},
  folder: "game/stages",
  flags: {flags: null},
  heard: {at: null},
  live: {connected: false, here: false, stage: "", camera: "free", frozen: false, profiling: false, recording: false, reason: "", canKeep: false},
  loading: {active: false},
  log: [],
  menus: {menus: []},
  shortcuts: {shortcuts: []},
  message: null,
  model: {model: null, changed: []},
  models: {files: []},
  options: {groups: []},
  picking: null,
  pieces: {pieces: []},
  place: "game/stages",
  play: {state: "stopped", framework: "", frameworks: [], program: "", problems: []},
  player: {status: null},
  project: {name: "", id: "", author: "", version: "", folder: "", stages: []},
  question: null,
  recent: {projects: null, first: false},
  saves: {folders: [], chosen: null},
  clashes: {clashes: []},
  waters: {waters: []},
  otherMods: {mods: [], changed: false, restartsGame: false},
  savesShown: false,
  scene: {stage: "", objects: []},
  script: {script: null},
  sound: {sound: null, changed: []},
  sounds: {names: []},
  stages: {names: [], own: []},
  talks: {talks: [], problem: ""},
  items: {items: []},
  missions: {missions: []},
  effects: {effects: []},
  plugins: {plugins: [], about: [], tools: []},
  cutscenes: {cutscenes: []},
  cast: {members: []},
  preview: {shown: null, zoomed: false},
  menu: {menu: {title: "", pieces: []}},
  state: {
    selected: null,
    selectedIds: [],
    box: null,
    mode: "edit",
    canPick: false,
    canShape: false,
    land: {placed: false, kind: "raise", paint: "Dirt", radius: 800, strength: 0.5, smallest: 200, largest: 4000},
    barrier: {height: 1000, lowest: 200, highest: 3000},
    pickedParts: 0,
    tool: "move",
    hour: 12,
    dayPart: 2,
    layer: 0,
    room: null,
    solids: false,
    paths: false,
    probes: false,
    scriptUnsaved: false,
    unsaved: false,
  },
};
const listeners = new Set<() => void>();

function subscribe(listener: () => void) {
  listeners.add(listener);
  return () => {
    listeners.delete(listener);
  };
}

function update(change: Partial<Latest>) {
  latest = {...latest, ...change};
  for (const listener of listeners) listener();
}

export function useLatest<Name extends Topic>(name: Name): Latest[Name] {
  return useSyncExternalStore(subscribe, () => latest[name]);
}

export const clearLog = () => update({log: []});
export const showSaves = (savesShown: boolean) => update({savesShown});
export const closeQuestion = () => update({question: null});
export const closeRecent = () => update({recent: {projects: null, first: false}});
export const keepFolder = (folder: string) => update({folder});
export const setPicking = (picking: Picking | null) => update({picking});
export const clearMessage = () => update({message: null});

function receive(event: Event) {
  switch (event.type) {
    case "scene": return update(event.stage === latest.scene.stage ? {scene: event} : {scene: event, arrivals: {}});
    case "arrivals": return update({arrivals: {...latest.arrivals, [event.stage]: event.arrivals}});
    case "log": return update({log: addLines(latest.log, event.lines)});
    case "profile": return event.profile && update({profiles: addProfile(latest.profiles, event.profile)});
    case "confirm": return update({question: event});
    case "showSaves": return showSaves(true);
    case "show": return;
    default: return update({[event.type]: event});
  }
}

export function useSend(): Send {
  const bridge = useBridge<Command, Event>();
  return useCallback((command) => bridge.dispatch(command), [bridge]);
}

export function useGoTo(): (place: string) => void {
  const send = useSend();
  return useCallback(
    (place) => {
      update({place});
      send({type: "tab", tab: place});
    },
    [send],
  );
}

export function useEditorMessages() {
  const send = useSend();
  const goTo = useGoTo();
  useBridgeEvent<Event>((event) => (event.type === "show" ? goTo(event.tab) : receive(event)));
  useEffect(() => send({type: "ready"}), [send]);
}
