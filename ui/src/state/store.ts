import {useBridge, useBridgeEvent} from "@getcreact/creact";
import {useCallback, useEffect, useSyncExternalStore} from "react";

import type {Aim, Example, Pointed, RawAnswer} from "luauflow/editor";
import {openPanel, setFinding} from "./layouts";
import {addLines, type ShownLine} from "./log";
import {addProfile} from "./profile";
import type {
  Triple,
  Actor,
  Arrival,
  CastMember,
  Clips,
  Command,
  Blade,
  CreatureMoves,
  CreatureProblem,
  Cutscene,
  EditorState,
  Event,
  FileChanges,
  FlowRun,
  KeptVersion,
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
  Place,
  OtherMods,
  OwnEffect,
  Plugin,
  PluginAbout, PluginTool,
  Play,
  PlayerStatus,
  Preview,
  Project,
  ProjectFiles,
  Building,
  PropKind,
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
  StageCamera,
  Water,
} from "./protocol";
import {panelOf, SEARCH, type WorkspaceKey} from "./workspaces";

export interface Pointing {
  aim: Aim;
  script: string;
  workspace: WorkspaceKey;
  told: string;
  pointed: Pointed | null;
}

interface Offer {
  script: string;
  example: Example;
}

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
  flow: {text: string; answer: RawAnswer | null};
  flowRun: {text: string; run: FlowRun | null};
  versions: {versions: KeptVersion[]; now: FileChanges};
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
  showsFlow: boolean;
  picking: Picking | null;
  pointing: Pointing | null;
  offer: Offer | null;
  worldPointed: {point: Triple | null; object: number | null};
  pieces: {pieces: Piece[]};
  places: Record<string, string>;
  play: Play;
  player: {status: PlayerStatus | null};
  project: Project;
  question: Question | null;
  recent: {projects: RecentProject[] | null; first: boolean};
  saves: Saves;
  otherMods: OtherMods;
  savesShown: boolean;
  scene: {stage: string; objects: ListedObject[]; removed: ListedObject[]};
  script: {script: OpenScript | null};
  sound: {sound: OpenSound | null; changed: string[]};
  sounds: {names: string[]};
  stages: {names: string[]; own: string[]; places: Place[]};
  props: {props: PropKind[]};
  buildings: {buildings: Building[]};
  state: EditorState;
  talks: {talks: Talk[]; problem: string};
  menu: {menu: ModMenu};
  items: {items: ModItem[]};
  missions: {missions: Mission[]};
  effects: {effects: OwnEffect[]};
  plugins: {plugins: Plugin[]; about: PluginAbout[]; tools: PluginTool[]};
  clashes: {clashes: ModClash[]};
  waters: {waters: Water[]};
  cameras: {cameras: StageCamera[]};
  creatures: {problems: CreatureProblem[]};
  unbuilt: {problems: string[]};
  moves: CreatureMoves;
  blade: Blade;
  moveFrame: {frame: number; playing: boolean};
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
  flow: {text: "", answer: null},
  flowRun: {text: "", run: null},
  versions: {versions: [], now: {added: [], changed: [], removed: []}},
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
  showsFlow: false,
  picking: null,
  pointing: null,
  offer: null,
  worldPointed: {point: null, object: null},
  pieces: {pieces: []},
  places: {},
  play: {state: "stopped", framework: "", frameworks: [], parts: [], program: "", problems: []},
  player: {status: null},
  project: {name: "", id: "", author: "", version: "", folder: "", stages: []},
  question: null,
  recent: {projects: null, first: false},
  saves: {folders: [], chosen: null},
  clashes: {clashes: []},
  waters: {waters: []},
  cameras: {cameras: []},
  creatures: {problems: []},
  unbuilt: {problems: []},
  moves: {object: null, loading: false, problem: "", reach: 0, moves: [], sounds: [], clips: []},
  blade: {move: "", frames: 0, reach: [], height: []},
  moveFrame: {frame: 0, playing: false},
  otherMods: {mods: [], changed: false, restartsGame: false},
  savesShown: false,
  scene: {stage: "", objects: [], removed: []},
  script: {script: null},
  sound: {sound: null, changed: []},
  sounds: {names: []},
  stages: {names: [], own: [], places: []},
  props: {props: []},
  buildings: {buildings: []},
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
    missing: false,
    sight: 4,
    whole: true,
    weather: 0,
    weathers: [],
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
export const usePlace = (panel: string) => useLatest("places")[panel] ?? panel;
export const setShowsFlow = (showsFlow: boolean) => update({showsFlow});
export const forgetPointed = () => update({worldPointed: {point: null, object: null}});
export const offerFlow = (offer: Offer | null) => update({offer});
export const setPointing = (pointing: Pointing | null) => update({pointing});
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
    case "show":
    case "place": return;
    default: return update({[event.type]: event});
  }
}

export function useSend(): Send {
  const bridge = useBridge<Command, Event>();
  return useCallback((command) => bridge.dispatch(command), [bridge]);
}

function keepPlace(place: string, send: Send) {
  const panel = panelOf(place);
  update(panel === "assets" && place !== panel ? {folder: place} : {places: {...latest.places, [panel]: place}});
  send({type: "tab", tab: place});
}

export function useGoTo(): (place: string) => void {
  const send = useSend();
  return useCallback(
    (place) => {
      if (place === SEARCH) return setFinding(true);
      keepPlace(place, send);
      openPanel(panelOf(place));
    },
    [send],
  );
}

export function useEditorMessages() {
  const send = useSend();
  const goTo = useGoTo();
  useBridgeEvent<Event>((event) => {
    switch (event.type) {
      case "show": return goTo(event.tab);
      case "place": return keepPlace(event.tab, send);
      default: return receive(event);
    }
  });
  useEffect(() => send({type: "ready"}), [send]);
}
