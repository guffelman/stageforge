import {useBridge, useBridgeEvent} from "@getcreact/creact";
import {useCallback, useEffect, useSyncExternalStore} from "react";

import type {Aim, Example, Pointed, RawAnswer} from "luauflow/editor";
import {openPanel, setFinding} from "./layouts";
import {addLines, type ShownLine} from "./log";
import {addProfile} from "./profile";
import {finishFields} from "./typing";
import type {
  Areas,
  Disc,
  Module,
  Triple,
  Actor,
  Arrival,
  CastMember,
  Clips,
  Command,
  Blade,
  CreatureClips,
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
  KeptWork,
  LiveFields,
  LiveScript,
  LiveWorld,
  Menu,
  Message,
  ModelDetails,
  Mission,
  ModClash,
  ModItem,
  ModMenu,
  OpenMarker,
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
  OpenedPhoto,
  Question,
  Start,
  Saves,
  ScriptHint,
  ScriptProblem,
  Shortcut,
  Send,
  Talk,
  Profile,
  Progress,
  ViewQuality,
  SuiteTest,
  TestRun,
  StageCamera,
  Water,
  PageRows,
  PaintState,
  World,
  WorldMap,
  WorldLayer,
  LayerShape,
  MapShapes,
  MapTiles,
  MarkerGroup,
  MarkerDetails,
  Markers,
  Uses,
  ViewMarker,
  ViewThing,
} from "./protocol";
import {nameStages} from "../courage";
import {addErrors, isChanged, type ScriptError} from "./scriptErrors";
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

interface Page {
  total: number;
  from: number;
  rows: PageRows[keyof PageRows][];
}

const NO_WORLD: World = {
  open: false,
  objects: 0,
  regions: 0,
  spots: 0,
  layers: 0,
  models: 0,
  added: 0,
  changed: 0,
  removed: 0,
  lost: 0,
  axes: ["X", "Y", "Z"],
  groups: [],
  conditions: [],
  target: null,
  canGoBack: false,
  canGoForward: false,
};

const NO_MAP: WorldMap = {square: null, lastLevel: 0, tile: 256, sea: null};

interface Latest {
  world: World;
  progress: Progress;
  quality: ViewQuality;
  map: WorldMap;
  tiles: MapTiles;
  mapShapes: MapShapes;
  outlineRow: {row: number | null; whole: string};
  drawn: ReadonlySet<string>;
  layers: {layers: WorldLayer[]};
  shape: {shape: LayerShape | null};
  markers: Markers;
  mapMarkers: {groups: MarkerGroup[]};
  marker: {marker: OpenMarker | null};
  markerDetails: MarkerDetails;
  viewMarkers: {markers: ViewMarker[]};
  viewThings: {things: ViewThing[]};
  uses: Uses;
  eye: {position: Triple | null; place: string; area: string; yaw: number};
  areas: Areas;
  area: {area: number | null; row: number | null};
  borders: {borders: [number, number][][][] | null};
  paint: PaintState;
  pages: Partial<Record<keyof PageRows, Page>>;
  actors: {actors: Actor[]};
  arrivals: Record<string, Arrival[]>;
  clips: Clips;
  fields: {fields: LiveFields | null};
  liveScripts: {id: number; scripts: LiveScript[]};
  tests: {run: TestRun | null};
  suite: {running: boolean; tests: SuiteTest[]};
  profiles: Profile[];
  scriptProblems: {problems: ScriptProblem[]};
  scriptErrors: ScriptError[];
  scriptHints: {hints: ScriptHint[]};
  flow: {text: string; answer: RawAnswer | null};
  flowRun: {text: string; run: FlowRun | null};
  versions: {versions: KeptVersion[]; now: FileChanges};
  versionKept: {kept: boolean};
  files: ProjectFiles;
  folder: string;
  flags: {flags: GameFlags | null};
  heard: {at: number | null};
  live: Live;
  liveWorld: LiveWorld;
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
  openedPhoto: OpenedPhoto | null;
  start: Start | null;
  recovery: {kept: KeptWork | null};
  modules: Module[];
  disc: Disc;
  saves: Saves;
  otherMods: OtherMods;
  savesShown: boolean;
  stagesShown: boolean;
  scene: {stage: string; objects: ListedObject[]; removed: ListedObject[]; gone: ListedObject[]};
  script: {script: OpenScript | null};
  sound: {sound: OpenSound | null; changed: string[]};
  sounds: {names: string[]};
  stages: {names: string[]; own: string[]; titles: Record<string, string>; places: Place[]};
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
  creatures: {problems: CreatureProblem[]; clips: CreatureClips[]};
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
  world: NO_WORLD,
  progress: {regions: 0, wanted: 0, models: 0, regionBytes: 0, modelBytes: 0, full: false, squeezed: false},
  quality: {step: "high", steps: [], scale: 100, stepScale: 100, ownScale: false, leastScale: 25, mostScale: 200, width: 0, height: 0},
  map: NO_MAP,
  tiles: {tiles: [], share: 0, waiting: 0, failed: 0, missing: 0, problem: ""},
  mapShapes: {layers: [], isTooWide: false},
  outlineRow: {row: null, whole: ""},
  drawn: new Set(),
  layers: {layers: []},
  shape: {shape: null},
  markers: {reading: false, problem: "", total: 0, kinds: []},
  mapMarkers: {groups: []},
  marker: {marker: null},
  markerDetails: {details: null, script: null},
  viewMarkers: {markers: []},
  viewThings: {things: []},
  uses: {model: "", count: 0, listed: 0, ready: false, done: 0, total: 0, unread: 0},
  eye: {position: null, place: "", area: "", yaw: 0},
  areas: {levels: [], areas: []},
  area: {area: null, row: null},
  borders: {borders: null},
  paint: {
    ready: false,
    problem: "",
    action: "paint",
    color: "#e03c31",
    alpha: 1,
    paintsColor: true,
    paintsAlpha: false,
    radius: 0,
    smallest: 0,
    largest: 0,
    strength: 1,
    softness: 0.5,
    addsCorners: false,
    isFull: false,
    staysOnMaterial: false,
    view: "model",
    pointed: null,
    materials: [],
  },
  pages: {},
  actors: {actors: []},
  arrivals: {},
  clips: {clips: [], playing: null, default: null, changed: false, motions: [], motion: ""},
  fields: {fields: null},
  liveScripts: {id: 0, scripts: []},
  tests: {run: null},
  suite: {running: false, tests: []},
  profiles: [],
  scriptProblems: {problems: []},
  scriptErrors: [],
  scriptHints: {hints: []},
  flow: {text: "", answer: null},
  flowRun: {text: "", run: null},
  versions: {versions: [], now: {added: [], changed: [], removed: []}},
  versionKept: {kept: false},
  files: {folders: [], assets: [], scripts: [], shaders: [], packs: [], prefabs: []},
  folder: "game/stages",
  flags: {flags: null},
  heard: {at: null},
  live: {connected: false, here: false, stage: "", camera: "free", frozen: false, profiling: false, recording: false, reason: "", canKeep: false},
  liveWorld: {state: "off", here: false, camera: "follow", steers: false, places: false, frozen: false, pace: 1, strangeWeather: "", freezes: false, advances: false, leftOut: 0, waits: 0, refusal: ""},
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
  project: {name: "", id: "", author: "", version: "", folder: "", saved: false, outdated: false, stages: []},
  question: null,
  openedPhoto: null,
  start: null,
  recovery: {kept: null},
  modules: [],
  disc: {there: true, path: "", problem: "", reading: false},
  saves: {folders: [], chosen: null},
  clashes: {clashes: []},
  waters: {waters: []},
  cameras: {cameras: []},
  creatures: {problems: [], clips: []},
  unbuilt: {problems: []},
  moves: {object: null, loading: false, problem: "", reach: 0, moves: [], sounds: [], clips: []},
  blade: {move: "", frames: 0, reach: [], height: []},
  moveFrame: {frame: 0, playing: false},
  otherMods: {mods: [], changed: false, restartsGame: false},
  savesShown: false,
  stagesShown: false,
  scene: {stage: "", objects: [], removed: [], gone: []},
  script: {script: null},
  sound: {sound: null, changed: []},
  sounds: {names: []},
  stages: {names: [], own: [], titles: {}, places: []},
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
export const showStages = (stagesShown: boolean) => update({stagesShown});
export const closeQuestion = () => update({question: null});
export const openPhoto = (openedPhoto: OpenedPhoto) => update({openedPhoto});
export const closePhoto = () => update({openedPhoto: null});
export const usePlace = (panel: string) => useLatest("places")[panel] ?? panel;
export const setShowsFlow = (showsFlow: boolean) => update({showsFlow});
export const forgetPointed = () => update({worldPointed: {point: null, object: null}});
export const offerFlow = (offer: Offer | null) => update({offer});
export const setPointing = (pointing: Pointing | null) => update({pointing});
export const setPicking = (picking: Picking | null) => update({picking});
export const dropPage = (list: keyof PageRows) => update({pages: {...latest.pages, [list]: undefined}});
export const clearMessage = () => update({message: null});

function withoutErrors(isFixed: (error: ScriptError) => boolean): Partial<Latest> {
  const {scriptErrors, message} = latest;
  const isTold = message?.failed && scriptErrors.some((error) => isFixed(error) && message.text.endsWith(error.text));
  return {scriptErrors: scriptErrors.filter((error) => !isFixed(error)), message: isTold ? null : message};
}

function receive(event: Event) {
  switch (event.type) {
    case "scene": return update(event.stage === latest.scene.stage ? {scene: event} : {scene: event, arrivals: {}});
    case "world": return update({world: event.open ? event : NO_WORLD});
    case "modules": return update({modules: event.modules});
    case "start": return update({start: event.open ? event : null});
    case "map": return update({map: {...NO_MAP, ...event}});
    case "drawn": return update({drawn: new Set([...latest.drawn, ...event.files])});
    case "page": return update({pages: {...latest.pages, [event.list]: event}});
    case "arrivals": return update({arrivals: {...latest.arrivals, [event.stage]: event.arrivals}});
    case "log":
      return update({
        log: addLines(latest.log, event.lines),
        scriptErrors: addErrors(latest.scriptErrors, event.lines, latest.files.scripts, latest.live.stage),
      });
    case "files": return update({files: event, ...withoutErrors((error) => isChanged(error, latest.files.scripts, event.scripts))});
    case "play": return update(event.state === "starting" ? {play: event, ...withoutErrors(() => true)} : {play: event});
    case "profile": return event.profile && update({profiles: addProfile(latest.profiles, event.profile)});
    case "confirm": return update({question: event});
    case "showSaves": return showSaves(true);
    case "showStages": return showStages(true);
    case "stages":
      nameStages(event.titles);
      return update({stages: event});
    case "finishTyping":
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

function finishTyping(send: Send) {
  finishFields();
  send({type: "typingFinished"});
}

export function useEditorMessages() {
  const send = useSend();
  const goTo = useGoTo();
  useBridgeEvent<Event>((event) => {
    switch (event.type) {
      case "show": return goTo(event.tab);
      case "place": return keepPlace(event.tab, send);
      case "finishTyping": return finishTyping(send);
      default: return receive(event);
    }
  });
  useEffect(() => send({type: "ready"}), [send]);
}
