import type {RawAnswer} from "luauflow/editor";

import type {GameKind, MissionGoal, StageBit} from "../courage";

export interface FileChanges {
  added: string[];
  changed: string[];
  removed: string[];
}

export interface KeptVersion {
  id: number;
  title: string;
  when: number;
  automatic: boolean;
  files: number;
  changes: FileChanges;
}

export type Triple = [number, number, number];
export type Tool = "move" | "turn" | "scale";

export interface Arrival {
  room: number;
  spawn: number;
}

export interface Destination extends Arrival {
  stage: string;
}

export interface Exit extends Destination {
  hour: number;
  layer: number;
  fade: number;
  fadeSpeed: number;
}

export type Kind = "spawn" | "exit" | "actor" | "door" | "area" | "model" | "creature" | "numberedExit" | "light" | "pathPoint" | "lamp" | "prop" | GameKind;

export type ModelUse = "solid" | "shown" | "water" | "barrier" | "creature";

export interface DayPart {
  sunlight: string;
  moonlight: string;
  shade: string;
  actorShade: string;
  fog: string;
  fogStart: number;
  fogEnd: number;
  sky: string;
  horizon: string;
  clouds: string;
  cloudShade: string;
  cloudCover: number;
  cloudShadow: number;
  groundLight: number;
}

export interface ScreenLook {
  glow: number;
  contrast: number;
  color: number;
  warmth: number;
  edges: number;
  grain: number;
  corners: number;
  haze: number;
  focus: number;
}

export interface StageCamera {
  name: string;
  title: string;
  use: string;
}

export type BakeQuality = "draft" | "good" | "best";
export interface StageLight {
  sky: string;
  parts: DayPart[];
  baked: boolean;
  bakeQuality: BakeQuality;
  screen: ScreenLook;
  music: string;
  camera: string;
}

export interface LampLook {
  color: string;
  reach: number;
  cone: number;
}

export interface FlameLook {
  size: number;
  height: number;
}

export interface Place {
  stage: string;
  title: string;
  objects: number;
  inWorld: boolean;
  group: string;
}

export interface Building {
  id: number;
  model: string;
  parts: number;
  size: Triple;
}

export interface PropKind {
  model: string;
  uses: number;
  readable: boolean;
  size: Triple;
}

export interface ListedObject {
  id: number;
  kind: Kind;
  name: string;
  tag: string;
  row: boolean;
  layer: number | null;
  room: number | null;
  params: string;
  angle: Triple;
  script: string;
  scriptSwitches: number[];
  ownEffect: string;
  placed: boolean;
  live: boolean;
  change: "" | "added" | "changed";
  arrival: number | null;
  path: {path: number; point: number; count: number; closed: boolean} | null;
  exit: Exit | null;
}

export interface OwnMaterial {
  name: string;
  effect: string;
}

export interface PlaceAxis {
  name: string;
  line: "x" | "y" | "z";
}

export interface SceneObject extends ListedObject {
  position: Triple;
  axes: [PlaceAxis, PlaceAxis, PlaceAxis];
  spot: Triple;
  scale: Triple | null;
  scriptValues: Record<string, OptionValue>;
  scriptLinks: ScriptLink[];
  modelFiles: GameFile[];
  materials: OwnMaterial[];
  model: string;
  modelProblem: string;
  facts: [string, string][];
  area: string;
  prop: {id: string; region: string; whole: string; split: boolean} | null;
  asset: WorldAsset | null;
  isRoom: boolean;
  triggers: boolean;
  sources: number[] | null;
  use: ModelUse;
  light: StageLight | null;
  lamp: LampLook | null;
  flame: FlameLook | null;
  loops: Record<string, boolean>;
}

export interface Clip {
  archive: string;
  file: string;
  frames: number;
  loops: boolean;
  source: string | null;
}

export interface Clips {
  clips: Clip[];
  playing: string | null;
  default: string | null;
  changed: boolean;
  motions: string[];
  motion: string;
}

export interface Actor {
  name: string;
  kind: Kind;
  uses: number;
  models: GameFile[];
}

export interface ScriptFile {
  stage: string;
  name: string;
}

export interface ScriptProperty {
  name: string;
  value: OptionValue;
}

export interface ScriptLink {
  name: string;
  method: string;
  target: number;
}

export interface ListedScript extends ScriptFile {
  changed: number;
  properties: ScriptProperty[];
  links: string[];
  events: string[];
  methods: string[];
  tests: string[];
}

export interface Plugin {
  name: string;
  on: boolean;
  values: Record<string, OptionValue>;
}

export interface Swing {
  from: number;
  to: number;
  usesBlade: boolean;
}

export interface CreatureMove {
  name: string;
  stands: number;
  numbers: Record<string, number>;
  swings: Swing[];
  hasClip: boolean;
}

export interface SoundMoment {
  name: string;
  isVoice: boolean;
  sounds: string[];
}

export interface CreatureMoves {
  object: number | null;
  loading: boolean;
  problem: string;
  reach: number;
  moves: CreatureMove[];
  sounds: SoundMoment[];
  clips: string[];
}

export interface Blade {
  move: string;
  frames: number;
  reach: number[];
  height: number[];
}

export interface CreatureProblem {
  object: number;
  text: string;
}

export interface CreatureClips {
  object: number;
  names: string[];
}

export interface PluginAbout {
  name: string;
  title: string;
  about: string;
  version: string;
  author: string;
  problem: string;
  builtIn: boolean;
  outdated: boolean;
  fromGit: boolean;
}

export interface PluginTool {
  plugin: string;
  name: string;
  properties: ScriptProperty[];
}

export interface OpenScript extends ScriptFile {
  shader: boolean;
  text: string;
}

export type PieceKind = "heading" | "text" | "missions" | "switch" | "choice" | "number" | "button";

export interface MenuPiece {
  kind: PieceKind;
  text: string;
  key?: string;
  help?: string;
  value?: OptionValue;
  choices?: string[];
  least?: number;
  most?: number;
  step?: number;
  action?: string;
}

export interface ModMenu {
  title: string;
  pieces: MenuPiece[];
}

export interface ModItem {
  name: string;
  key: string;
  number: number;
  found: string;
  text: string;
  model: number | string;
  picture: number | string;
  action: string;
  value: OptionValue;
  use: string;
  used: {action: string; value: OptionValue};
}

export interface MissionStep {
  text: string;
  goal: MissionGoal;
  value: OptionValue;
  count: number;
  stage: string;
  reward: {action: string; value: OptionValue};
}

export interface Mission {
  name: string;
  key: string;
  number: number;
  steps: MissionStep[];
}

export interface OwnEffect {
  number: number;
  name: string;
  from: number;
  color: string;
  picture: string;
  size: number;
  amount: number;
  speed: number;
  life: number;
  area: number;
}

export interface Look {
  eye: Triple;
  target: Triple;
  fov?: number;
}

export type LinkPose = "turn" | "surprise" | "look_around" | "look_up" | "nod" | "crouch" | "gape";
export type Move = "stand" | "walk" | "run" | "place" | "hide" | LinkPose;

export interface Act {
  move: Move;
  position?: Triple;
  yaw?: number;
}

export interface CastClip {
  archive: string;
  file: string;
  entry: number;
  loops: boolean;
}

export interface CastPart extends Act {
  actor: string;
  home: Triple;
  clip?: CastClip;
}

export interface CastMember {
  id: number;
  actor: string;
  home: Triple;
  clips: CastClip[];
}

export interface Shot {
  from: Look;
  to?: Look;
  seconds?: number;
  text?: string;
  voice?: number;
  mood?: number;
  link?: Act;
  cast?: CastPart[];
  fadeIn?: boolean;
  fadeOut?: boolean;
  flag?: number;
  switch?: number;
  signal?: string;
}

export interface Cutscene {
  name: string;
  stage: string;
  number: number;
  shots: Shot[];
  next?: Destination;
}

export interface Preview {
  shown: {number: number; shot: number; text: string; dark: number} | null;
  zoomed: boolean;
}

interface ShotPlace {
  number: number;
  shot: number;
}

type ViewEnd = ShotPlace & {end: "from" | "to"};

export type TalkKind = "say" | "ask" | "check" | "do" | "go";

export interface TalkAnswer {
  text?: string;
  steps: TalkStep[];
}

export interface TalkStep {
  kind: TalkKind;
  text?: string;
  name?: string;
  value?: number;
  count?: number;
  answers?: TalkAnswer[];
}

export interface Talk {
  name: string;
  number: number;
  window: number;
  voice?: number;
  mood?: number;
  steps: TalkStep[];
}

export interface ProjectAsset {
  path: string;
  kind: "model" | "picture" | "motion" | "sound";
}

export interface ShaderFile {
  name: string;
  on: boolean;
  problem: string;
}

export interface TexturePack {
  name: string;
  on: boolean;
  pictures: number;
}

export interface ProjectFiles {
  folders: string[];
  assets: ProjectAsset[];
  scripts: ListedScript[];
  shaders: ShaderFile[];
  packs: TexturePack[];
  prefabs: string[];
}

export type LogSource = "game" | "engine" | "mods" | "command";
export type LogLevel = "debug" | "info" | "warning" | "error";

export interface LogLine {
  source: LogSource;
  level: LogLevel;
  time: string;
  mod: string;
  text: string;
}
export type Mode = "edit" | "pieces" | "land" | "barrier" | "point" | "paint";
export type Paint = "Grass" | "Dirt" | "Rock" | "Sand" | "Snow";

export interface LandBrush {
  placed: boolean;
  kind: "raise" | "lower" | "smooth" | "flatten" | "paint";
  paint: Paint;
  radius: number;
  strength: number;
  smallest: number;
  largest: number;
}

export type Landform = "meadow" | "hills" | "mountains" | "dunes" | "snow";

export type PlantChoice = {ready: string} | {piece: string};

export interface Piece {
  title: string;
  stage: string;
  own: boolean;
  picture: string | null;
}

export interface GameFile {
  archive: string;
  file: string;
}

export interface ModelPicture {
  name: string;
  width: number;
  height: number;
  preview: string | null;
  source: string | null;
}

export type AlphaMode = "opaque" | "cutout" | "blend";

export interface ModelMaterial {
  name: string;
  effect: string;
  alpha: AlphaMode | null;
  doubleSided: boolean;
  colors: Record<string, string>;
  pictures: string[];
  changed: boolean;
}

export interface ModelDetails extends GameFile {
  triangles: number;
  joints: number;
  source: string;
  painted: boolean;
  pictures: ModelPicture[];
  materials: ModelMaterial[];
}

export interface PaintMaterial {
  name: string;
  takesColor: boolean;
  takesAlpha: boolean;
  note: string;
  painted: boolean;
}

export type PaintView = "model" | "colors" | "alpha";

export interface PaintBrush {
  action: "paint" | "erase" | "fill" | "pick";
  color: string;
  alpha: number;
  paintsColor: boolean;
  paintsAlpha: boolean;
  radius: number;
  strength: number;
  softness: number;
  addsCorners: boolean;
  staysOnMaterial: boolean;
}

export interface PaintState extends PaintBrush {
  ready: boolean;
  problem: string;
  smallest: number;
  largest: number;
  isFull: boolean;
  view: PaintView;
  pointed: number | null;
  materials: PaintMaterial[];
}

export interface SoundEdit {
  from: number;
  to: number;
  volume: number;
  fadeIn: number;
  fadeOut: number;
  loops: boolean;
  loopFrom: number;
}

export interface OpenSound extends SoundEdit {
  name: string;
  source: string;
  changed: boolean;
  seconds: number;
  peaks: number[];
  loudest: number;
  evenVolume: number;
  problem: string;
}

export interface EditorState {
  mode: Mode;
  canPick: boolean;
  canShape: boolean;
  land: LandBrush;
  barrier: {height: number; lowest: number; highest: number};
  pickedParts: number;
  selected: SceneObject | null;
  selectedIds: number[];
  box: {left: number; top: number; width: number; height: number} | null;
  tool: Tool;
  hour: number;
  dayPart: number;
  layer: number | null;
  room: number | null;
  solids: boolean;
  paths: boolean;
  probes: boolean;
  missing: boolean;
  sight: number;
  whole: boolean;
  weather: number;
  weathers: string[];
  scriptUnsaved: boolean;
  unsaved: boolean;
}

export interface SavedGame {
  file: string;
  name: string;
  slot: number;
  player: string;
  stage: string;
}

export interface SaveFolder {
  title: string;
  path: string;
  added: boolean;
  games: SavedGame[];
}

export interface Saves {
  folders: SaveFolder[];
  chosen: {file: string; name: string; slot: number} | null;
}

export type WorldPart = "regions" | "lists" | "catalogue" | "layers" | "markers";
export type GamePart = "mods" | "scripting" | "launcher" | "saves" | "options" | "log" | "worlds";

export interface Play {
  state: "stopped" | "starting" | "playing" | "stopping";
  framework: string;
  frameworks: {id: string; title: string; place: {one: string; many: string}}[];
  parts: GamePart[];
  program: string;
  problems: string[];
}

export interface OtherMod {
  folder: string;
  name: string;
  version: string;
  author: string;
  on: boolean;
  groups: OptionGroup[];
  problem: string | null;
}

export interface Water {
  object: number;
  deepest: number;
  canSwim: boolean;
  hasWayOut: boolean;
}

export interface ModClash {
  first: string;
  second: string;
  shared: string[];
}

export interface OtherMods {
  mods: OtherMod[];
  changed: boolean;
  restartsGame: boolean;
}

export interface PlayerStatus {
  numbers: Record<string, number>;
  items: number[];
  wolf: boolean;
}

export type OptionValue = boolean | number | string;

export interface GameOption {
  id: string;
  label: string;
  heading: string;
  help: string;
  note: string;
  unit: string;
  needsGame: boolean;
  value: OptionValue;
  choices: {value: OptionValue; label: string}[];
  range: {least: number; most: number; step: number} | null;
}

export interface OptionGroup {
  title: string;
  options: GameOption[];
}

export interface GameFlags {
  events: number[];
  switches: number[];
  room: number;
}

export interface LiveFields {
  type: string;
  values: {name: string; value: string}[];
}

export interface Cost {
  name: string;
  seconds: number;
  slowest: number;
  calls: number;
}

export interface Profile {
  frames: number;
  seconds: number;
  slowest: number;
  parts: Cost[];
  actors: Cost[];
  scripts: Cost[];
}

export type TestState = "waiting" | "running" | "passed" | "failed";

export interface TestPhoto {
  name: string;
  taken: string;
  saved: string;
  change: string;
  problem: string;
}

export interface SuiteTest {
  number: number;
  file: string;
  name: string;
  state: TestState;
  problem: string;
  said: string;
  photos: TestPhoto[];
  seconds: number;
}

export interface TestRun {
  script: string;
  done: boolean;
  results: {name: string; problem: string}[];
}

export interface LiveScript {
  name: string;
  values: {name: string; value: OptionValue; fixed: boolean}[];
}

export interface ScriptProblem {
  line: number;
  text: string;
}

export interface FlowRun {
  steps: [number, number][];
  values: [number, number, string][];
  paused: number | null;
}

export interface ScriptHint {
  name: string;
  detail: string;
}

export type CameraMode = "free" | "follow" | "game" | "steer";

export interface Live {
  connected: boolean;
  here: boolean;
  stage: string;
  camera: CameraMode;
  frozen: boolean;
  profiling: boolean;
  recording: boolean;
  reason: string;
  canKeep: boolean;
}

export interface LiveWorld {
  state: "off" | "connecting" | "connected";
  here: boolean;
  camera: CameraMode;
  steers: boolean;
  places: boolean;
  frozen: boolean;
  pace: number;
  strangeWeather: string;
  freezes: boolean;
  advances: boolean;
  leftOut: number;
  waits: number;
  refusal: string;
}

export interface Project {
  name: string;
  id: string;
  author: string;
  version: string;
  folder: string;
  saved: boolean;
  outdated: boolean;
  stages: string[];
}

export interface KeptWork {
  stage: string;
  script: string;
  minutes: number;
  changed: string[];
  aside: string;
}

export interface RecentProject {
  name: string;
  path: string;
  there: boolean;
  module: string;
  problem: string;
}

export interface Module {
  id: string;
  plugin: string;
  title: string;
  about: string;
  version: string;
  state: "ready" | "missing" | "needsConsent" | "needsRestart" | "failed";
  reason: string;
  disc: boolean;
}

export interface Disc {
  there: boolean;
  path: string;
  problem: string;
  reading: boolean;
}

export type StartStep = "modules" | "projects";

export interface Start {
  step: StartStep;
  first: boolean;
  last: string;
  projects: RecentProject[];
  asks: {name: string; path: string; module: string} | null;
}

export interface Message {
  text: string;
  failed: boolean;
  hasLog?: boolean;
}

export interface Menu {
  title: string;
  items: {title: string; command: Command | null; keys: string; enabled: boolean; checked: boolean}[];
}

export interface Shortcut {
  title: string;
  keys: string;
}

export type Json = string | number | boolean | null | Json[] | {[key: string]: Json};

export interface SpotRow {
  spot: number;
  title: string;
  group: string;
  place: string;
}

export interface AssetKindInfo {
  title: string;
  icon: string;
}

export interface WorldAsset {
  title: string;
  kind: AssetKindInfo | null;
  area: string;
  tags: string[];
  size: Triple;
  readable: boolean;
}

export type PictureState = 0 | 1 | 2 | 3;

export interface AssetRow extends WorldAsset {
  model: string;
  picture: string;
  state: PictureState;
}

export type FacetName = "kind" | "area" | "tag";

export interface FacetRow {
  name: string;
  title: string;
  icon: string;
  count: number;
}

export interface UseRow {
  use: number;
  object: string;
  region: string;
  position: Triple;
  place: string;
  area: string;
  distance: number;
}

export interface ChangeRow {
  type: "change";
  id: number;
  told: "added" | "changed" | "removed";
  lost: boolean;
  title: string;
  kind: AssetKindInfo | null;
  position: Triple;
}

export interface PlacedRow {
  region: string;
  object: string;
  whole: string;
  title: string;
  icon: string;
}

export type OutlineRow =
  | {type: "changes"; key: string; title: string; count: number; open: boolean}
  | ChangeRow
  | {type: "group"; key: string; title: string; icon: string; count: number; open: boolean}
  | ({type: "item"; key: string; count: number; distance: number; open: boolean} & PlacedRow)
  | ({type: "piece"} & PlacedRow);

export interface PieceRow {
  id: number;
  title: string;
  model: string;
  kind: AssetKindInfo | null;
  change: ListedObject["change"];
  building: string;
}

export interface ShapeRow {
  layer: number;
  id: string;
  title: string;
  distance: number;
}

export type AreaRow = {key: string; depth: number; title: string; note: string} & (
  | {type: "world" | "group"; count: number; open: boolean}
  | {type: "area"; area: number; count: number; open: boolean; more: boolean; icon?: string; color?: Triple | null}
  | {type: "spot"; spot: number}
  | {type: "marker"; marker: number}
);

export interface Area {
  title: string;
  level: number;
  parent: number | null;
  x: number;
  z: number;
  size: number;
}

export interface Areas {
  levels: string[];
  areas: Area[];
}

export interface PageRows {
  areas: AreaRow;
  spots: SpotRow;
  assets: AssetRow;
  facets: FacetRow;
  uses: UseRow;
  outline: OutlineRow;
  changes: ChangeRow;
  pieces: PieceRow;
  shapes: ShapeRow;
  markers: MarkerRow;
  markersHere: MarkerRow;
  markerCounts: number;
}

export interface MarkerKind {
  title: string;
  group: string;
  color: Triple;
  file: string | null;
  count: number;
  on: boolean;
}

export interface Markers {
  reading: boolean;
  problem: string;
  total: number;
  kinds: MarkerKind[];
}

export interface MarkerRow {
  marker: number;
  kind: number;
  title: string;
  file: string | null;
  position: Triple;
}

export type Sides = [west: number, north: number, east: number, south: number];

export interface MarkerGroup extends MarkerRow {
  count: number;
  around: Sides;
}

export interface ViewMarker extends MarkerRow {
  left: number;
  top: number;
}

export interface ViewThing {
  left: number;
  top: number;
}

export interface OpenMarker extends MarkerRow {
  id: string;
  place: string;
}

export interface DetailRow {
  title: string;
  value: string;
  target: "marker" | "model" | "script" | null;
  targetId: string;
  certain: boolean;
}

export interface DetailSection {
  id: string;
  title: string;
  rows: DetailRow[];
  sections: DetailSection[];
}

export interface MarkerDetails {
  details: {reading: boolean; problem: string; sections: DetailSection[]} | null;
  script: {id: string; reading: boolean; problem: string; title: string; language: string; text: string} | null;
}

export interface MapSquare {
  x: number;
  z: number;
  size: number;
}

export interface WorldMap {
  square: MapSquare | null;
  lastLevel: number;
  tile: number;
  sea: (MapSquare & {file: string}) | null;
}

export type TileAt = [level: number, x: number, y: number];

export interface MapTile {
  level: number;
  x: number;
  y: number;
  file: string;
}

export interface MapTiles {
  tiles: MapTile[];
  share: number;
  waiting: number;
  failed: number;
  missing: number;
  problem: string;
}

export interface MapShape {
  id: string;
  points: [number, number][];
  closed: boolean;
}

export interface MapShapes {
  layers: {layer: number; color: Triple; shapes: MapShape[]; hasMore: boolean}[];
  isTooWide: boolean;
}

export interface WorldLayer {
  layer: number;
  title: string;
  icon: string;
  color: Triple;
  on: boolean;
  count: number;
  reading: boolean;
  problem: string;
}

export interface ShapeLink {
  id: string;
  layer: number;
  layerTitle: string;
  title: string | null;
}

export interface LayerShape {
  layer: number;
  layerTitle: string;
  icon: string;
  color: Triple;
  id: string;
  title: string;
  place: string;
  points: number;
  length: number;
  width: number;
  closed: boolean;
  facts: [string, string][];
  links: ShapeLink[];
  searching: boolean;
  reach: number;
  linkProblem: string;
  linkCount: number;
}

export interface Uses {
  model: string;
  count: number;
  listed: number;
  ready: boolean;
  done: number;
  total: number;
  unread: number;
}

export interface World {
  open: boolean;
  objects: number;
  regions: number;
  spots: number;
  layers: number;
  models: number;
  added: number;
  changed: number;
  removed: number;
  lost: number;
  axes: [string, string, string];
  groups: string[];
  conditions: {name: string; on: boolean}[];
  target: string | null;
  canGoBack: boolean;
  canGoForward: boolean;
}

export interface ViewQuality {
  step: string;
  steps: string[];
  scale: number;
  stepScale: number;
  ownScale: boolean;
  leastScale: number;
  mostScale: number;
  width: number;
  height: number;
}

export interface Progress {
  regions: number;
  wanted: number;
  models: number;
  regionBytes: number;
  modelBytes: number;
  full: boolean;
  squeezed: boolean;
}

export type Event =
  | ({type: "world"} & (World | {open: false}))
  | ({type: "progress"} & Progress)
  | ({type: "quality"} & ViewQuality)
  | ({type: "map"} & Partial<WorldMap>)
  | ({type: "tiles"} & MapTiles)
  | ({type: "areas"} & Areas)
  | {type: "area"; area: number | null; row: number | null}
  | {type: "borders"; borders: [number, number][][][] | null}
  | ({type: "mapShapes"} & MapShapes)
  | {type: "outlineRow"; row: number | null; whole: string}
  | {type: "drawn"; files: string[]}
  | {type: "layers"; layers: WorldLayer[]}
  | {type: "shape"; shape: LayerShape | null}
  | ({type: "markers"} & Markers)
  | {type: "mapMarkers"; groups: MarkerGroup[]}
  | {type: "marker"; marker: OpenMarker | null}
  | ({type: "markerDetails"} & MarkerDetails)
  | {type: "viewMarkers"; markers: ViewMarker[]}
  | {type: "viewThings"; things: ViewThing[]}
  | ({type: "uses"} & Uses)
  | {type: "eye"; position: Triple | null; place: string; yaw: number}
  | {type: "page"; list: keyof PageRows; total: number; from: number; rows: PageRows[keyof PageRows][]}
  | {type: "place"; tab: string}
  | {type: "show"; tab: string}
  | {type: "finishTyping"}
  | {type: "showSaves"}
  | {type: "showStages"}
  | ({type: "confirm"} & Question)
  | {type: "menus"; menus: Menu[]}
  | {type: "shortcuts"; shortcuts: Shortcut[]}
  | ({type: "project"} & Project)
  | ({type: "start"; open: true} & Start)
  | {type: "start"; open: false}
  | {type: "recovery"; kept: KeptWork | null}
  | {type: "modules"; modules: Module[]}
  | ({type: "disc"} & Disc)
  | {type: "stages"; names: string[]; own: string[]; titles: Record<string, string>; places: Place[]}
  | {type: "props"; props: PropKind[]}
  | {type: "buildings"; buildings: Building[]}
  | {type: "actors"; actors: Actor[]}
  | {type: "pieces"; pieces: Piece[]}
  | {type: "models"; files: GameFile[]}
  | ({type: "paint"} & PaintState)
  | {type: "model"; model: ModelDetails | null; changed: string[]}
  | {type: "sounds"; names: string[]}
  | {type: "sound"; sound: OpenSound | null; changed: string[]}
  | {type: "talks"; talks: Talk[]; problem: string}
  | {type: "menu"; menu: ModMenu}
  | {type: "items"; items: ModItem[]}
  | {type: "missions"; missions: Mission[]}
  | {type: "effects"; effects: OwnEffect[]}
  | {type: "plugins"; plugins: Plugin[]; about: PluginAbout[]; tools: PluginTool[]}
  | {type: "cutscenes"; cutscenes: Cutscene[]}
  | {type: "cast"; members: CastMember[]}
  | ({type: "preview"} & Preview)
  | {type: "heard"; at: number | null}
  | {type: "scene"; stage: string; objects: ListedObject[]; removed: ListedObject[]; gone: ListedObject[]}
  | ({type: "state"} & EditorState)
  | ({type: "clips"} & Clips)
  | ({type: "files"} & ProjectFiles)
  | {type: "script"; script: OpenScript | null}
  | {type: "scriptProblems"; problems: ScriptProblem[]}
  | {type: "scriptHints"; hints: ScriptHint[]}
  | {type: "flow"; text: string; answer: RawAnswer}
  | {type: "worldPointed"; point: Triple | null; object: number | null}
  | {type: "versions"; versions: KeptVersion[]; now: FileChanges}
  | {type: "versionKept"; kept: boolean}
  | {type: "flowRun"; text: string; run: FlowRun | null}
  | {type: "arrivals"; stage: string; arrivals: Arrival[]}
  | ({type: "play"} & Play)
  | ({type: "live"} & Live)
  | ({type: "liveWorld"} & LiveWorld)
  | {type: "player"; status: PlayerStatus | null}
  | {type: "options"; groups: OptionGroup[]}
  | {type: "flags"; flags: GameFlags | null}
  | {type: "fields"; fields: LiveFields | null}
  | {type: "liveScripts"; id: number; scripts: LiveScript[]}
  | {type: "tests"; run: TestRun | null}
  | {type: "suite"; running: boolean; tests: SuiteTest[]}
  | {type: "profile"; profile: Profile | null}
  | ({type: "saves"} & Saves)
  | ({type: "otherMods"} & OtherMods)
  | {type: "clashes"; clashes: ModClash[]}
  | {type: "waters"; waters: Water[]}
  | {type: "cameras"; cameras: StageCamera[]}
  | ({type: "moves"} & CreatureMoves)
  | ({type: "blade"} & Blade)
  | {type: "moveFrame"; frame: number; playing: boolean}
  | {type: "creatures"; problems: CreatureProblem[]; clips: CreatureClips[]}
  | {type: "unbuilt"; problems: string[]}
  | {type: "log"; lines: LogLine[]}
  | {type: "loading"; active: boolean}
  | ({type: "message"} & Message);

export type Edit = Partial<Omit<SceneObject, "id" | "kind" | "tag" | "row" | "layer" | "room" | "placed" | "arrival" | "path" | "live">> & {preview?: boolean};

export type SwitchCommand = {type: "openProject" | "createProject" | "copyProject"; path: string; module?: string; save?: boolean; sure?: boolean};

export type VersionCommand = ({type: "goBackTo"; id: number} | {type: "bringBack"; id: number; file: string}) & {save?: boolean; sure?: boolean};

export type PlayCommand = {type: "playGame"; sure?: boolean; move?: boolean; choose?: boolean};

export type CreateCommand = {type: "create"; title?: string; save?: boolean};

export type GameCommand =
  | PlayCommand
  | {type: "stopGame" | "quit"; sure?: boolean; save?: boolean}
  | SwitchCommand
  | VersionCommand;

export interface OpenedPhoto {
  test: number;
  photo: number;
}

export type Question =
  | {reason: "unsaved"; command: LeaveCommand}
  | {reason: "running"; command: GameCommand}
  | {reason: "program" | "disc"; command: PlayCommand}
  | {reason: "stageName"; command: CreateCommand};

export type LeaveCommand =
  | (({type: "open"; stage: string} | {type: "follow" | "quit" | "exportMod"}) & {save?: boolean})
  | CreateCommand
  | SwitchCommand
  | VersionCommand;

export type Command =
  | {type: "selectAll" | "copy" | "paste" | "frame" | "deselect"}
  | {type: "show"; tab: string}
  | {type: "putBack"; ids: number[]}
  | {type: "typingFinished"}
  | {type: "ready" | "takeBack" | "dropUnsaved" | "import" | "remove" | "duplicate" | "undo" | "redo" | "save" | "ground"}
  | {type: "animate" | "replaceClip" | "makeDefault" | "restoreDefault" | "restoreClip" | "showMod"}
  | {type: "newScript" | "stageScript"; empty?: boolean}
  | {type: "addExit" | "addArrival" | "addLand" | "addLight" | "addLamp" | "addWeather" | "clearPiece"}
  | {type: "takeSky"; stage: string}
  | {type: "mode"; mode: Mode}
  | {type: "keepPiece" | "addPiece" | "removePiece"; title: string}
  | ({type: "brush"} & Partial<Pick<LandBrush, "kind" | "paint" | "radius" | "strength">>)
  | {type: "resizeBrush"; by: number}
  | ({type: "paintBrush"} & Partial<PaintBrush>)
  | {type: "fillPaint"; material: number}
  | {type: "clearPaint"}
  | {type: "paintView"; view: PaintView}
  | {type: "barrierHeight"; height: number}
  | {type: "shapeLand"; form: Landform; seed: number; height: number; cliffs: boolean; preview: boolean}
  | ({type: "plant"; grounds: Paint[]; spacing: number; most: number; seed: number} & PlantChoice)
  | ({type: "clearPlants"} & PlantChoice)
  | {type: "arrivals"; stage: string}
  | {type: "chooseGame" | "chooseSave" | "addSaves" | "findSaves" | "showSaves"}
  | {type: "removeSaves"; folder: string}
  | {type: "runCode"; code: string}
  | ({type: "openModel"} & GameFile)
  | {type: "closeModel" | "editModel" | "loadModel" | "restoreModel"}
  | {type: "editPicture" | "loadPicture" | "restorePicture" | "restoreMaterial"; name: string}
  | {type: "material"; name: string; alpha?: AlphaMode; doubleSided?: boolean; colors?: Record<string, string>; hasEffect?: boolean}
  | {type: "openSound" | "hearSound"; name: string}
  | {type: "addSound" | "loadSound" | "exportSound" | "restoreSound" | "stopSound"}
  | {type: "playSound"; at: number}
  | {type: "playInGame"; number: number}
  | ({type: "editSound"} & Partial<SoundEdit>)
  | {type: "editTalk"; talk: Talk}
  | {type: "removeTalk"; number: number}
  | {type: "editMenu"; menu: ModMenu}
  | {type: "editItems"; items: ModItem[]}
  | {type: "editMissions"; missions: Mission[]}
  | {type: "editEffects"; effects: OwnEffect[]}
  | {type: "editPlugins"; plugins: Plugin[]}
  | {type: "copyFeature"; name: string}
  | {type: "addPlugin"}
  | {type: "downloadPlugin"; address: string}
  | {type: "removePlugin"; name: string}
  | {type: "updatePlugin"; name: string}
  | {type: "runPluginTool"; plugin: string; name: string; values: Record<string, OptionValue>}
  | {type: "editCutscenes"; cutscenes: Cutscene[]}
  | {type: "newCutscene"; name: string; number: number}
  | {type: "addShot" | "previewScene"; number: number}
  | ({type: "takeView" | "showView"} & ViewEnd)
  | ({type: "takeSpot"; move: Move; part?: number} & ShotPlace)
  | ({type: "addToCast"; id: number} & ShotPlace)
  | {type: "openMoves"; id: number}
  | {type: "closeMoves"}
  | ({type: "setMomentSounds"} & SoundMoment)
  | {type: "chooseMove"; move: string}
  | {type: "playMove"; on: boolean}
  | {type: "seekMove"; at: number}
  | {type: "editMove"; move: string; swing: number | null; values: Record<string, number>}
  | {type: "stopPreview" | "usualLens"}
  | {type: "setNumber"; name: string; value: number}
  | {type: "setItem"; slot: number; item: number}
  | {type: "transform"}
  | {type: "setOption"; id: string; value: OptionValue}
  | {type: "setFlag"; flag: number; on: boolean}
  | {type: "setSwitch"; number: number; room: number; on: boolean}
  | {type: "setField"; name: string; value: string}
  | {type: "useSave"; file?: string; slot?: number}
  | {type: "newProject" | "chooseProject"; module?: string}
  | {type: "chooseProjectFolder" | "recentProjects" | "saveProjectAs" | "chooseModule" | "showModules" | "lookAgain" | "closeStart" | "chooseDisc"}
  | {type: "allowPlugin"; plugin: string}
  | {type: "turnArea"; key: string}
  | {type: "selectArea"; area: number | null; go?: boolean}
  | {type: "showBorders"; on: boolean}
  | {type: "showProject" | "leaveOut" | "exportMod"; save?: boolean}
  | ({type: "editProject"} & Partial<Pick<Project, "name" | "author" | "version">>)
  | {type: "tab"; tab: string}
  | GameCommand
  | {type: "framework"; id: string}
  | {type: "connectGame" | "placePlayer" | "keepPlace" | "restartHere" | "addMod"}
  | {type: "testObject"; id: number; bits: StageBit[]}
  | {type: "editInBlender"; id: number}
  | {type: "addEffect"; number: number}
  | {type: "addReady"; name: string}
  | {type: "connect"; id: number; sources: number[]}
  | {type: "removeMod"; folder: string}
  | {type: "setModOn"; folder: string; on: boolean}
  | {type: "setModOption"; folder: string; id: string; value: OptionValue}
  | {type: "resetModOptions"; folder: string}
  | {type: "restartOnChange"; on: boolean}
  | {type: "liveCamera" | "worldCamera"; camera: CameraMode}
  | {type: "placeInWorld" | "leaveGame"}
  | {type: "freeze" | "freezeWorld"; on: boolean}
  | {type: "advance" | "advanceWorld"}
  | {type: "profile"; on: boolean}
  | {type: "runTests"; script: string; names: string[]}
  | {type: "runSuite"; file: string; name: string}
  | {type: "stopSuite"}
  | {type: "keepPhoto"; test: number; photo: number}
  | {type: "newTest"; title: string}
  | {type: "recordTest"; on: boolean}
  | {type: "setLiveValue"; id: number; script: string; name: string; value: OptionValue}
  | {type: "play"; archive: string; file: string}
  | {type: "setScript" | "chooseMotion"; name: string}
  | {type: "actorScript"; name: string; empty?: boolean}
  | {type: "setLinks"; id: number; links: ScriptLink[]}
  | {type: "setScriptValue"; name: string; value: OptionValue | null}
  | ({type: "openScript"} & ScriptFile)
  | {type: "newUse"; name: string; from: string}
  | {type: "editScript"; text: string}
  | {type: "askFlow"; text: string}
  | {type: "watchFlow"; on: boolean}
  | {type: "showVersions"}
  | {type: "keepVersion"; title: string}
  | {type: "goBackTo"; id: number}
  | {type: "bringBack"; id: number; file: string}
  | {type: "forgetVersion"; id: number}
  | {type: "pauseFlow"; at: number | null}
  | {type: "forceFlow"; first: number; last: number}
  | {type: "tryFlow"; script: string; method: string; given: OptionValue[]}
  | {type: "askHints"; line: number; column: number}
  | {type: "newShader"; title: string; text: string}
  | {type: "newEffect"; material: string; text: string}
  | {type: "addPack"}
  | {type: "keepPrefab"; title: string}
  | {type: "addPrefab" | "removePrefab" | "showPrefab"; name: string}
  | {type: "turnPack"; name: string; on: boolean}
  | {type: "raisePack"; name: string}
  | {type: "showPack"; name: string}
  | {type: "openShader"; name: string}
  | {type: "turnShader"; name: string; on: boolean}
  | {type: "saveScript" | "closeScript" | "openScriptOutside"}
  | {type: "addAssets"; folder: string}
  | {type: "addFolder"; parent: string; name: string}
  | {type: "useAsset" | "showAsset" | "convertAsset"; path: string}
  | {type: "placeAt"; x: number; y: number; command: Command}
  | {type: "snap" | "solids" | "paths" | "probes" | "missing"; on?: boolean}
  | {type: "sight"; value: number}
  | {type: "quality"; step: string}
  | {type: "viewScale"; percent: number | null}
  | {type: "pickWhole"; on: boolean}
  | {type: "addProp"; model: string}
  | {type: "page"; list: keyof PageRows; query: Json; from: number; count: number}
  | {type: "closePage"; list: keyof PageRows}
  | {type: "mapView"; tiles: TileAt[]; onScreen: number; box: [west: number, north: number, east: number, south: number] | null}
  | {type: "turnLayer"; layer: number; on: boolean}
  | {type: "selectShape"; layer: number; id: string; go?: boolean}
  | {type: "dropShape" | "dropMarker" | "stopUses" | "putAllBack"}
  | {type: "markerView"; box: Sides | null; apart: number}
  | {type: "turnMarkers"; kinds: number[]; on: boolean}
  | {type: "selectMarker"; marker: number; go?: boolean}
  | {type: "goToMarker" | "openMarkerScript"; id: string}
  | {type: "showUses"; model: string}
  | {type: "goToObject"; region: string; object: string; model: string; position: Triple}
  | {type: "turnOutline"; key: string}
  | {type: "pickRow"; region: string; object: string; whole: boolean; add?: boolean; frame?: boolean}
  | {type: "pickPiece" | "goToChange"; id: number}
  | {type: "goToSpot"; spot: number}
  | {type: "goToPoint"; numbers: Triple}
  | {type: "goAbove"; x: number; z: number}
  | {type: "goBack" | "goForward" | "stayHere"}
  | {type: "condition"; name: string; on: boolean}
  | LeaveCommand
  | {type: "select"; id: number; frame?: boolean; add?: boolean}
  | {type: "add"; name: string}
  | {type: "addShape"; shape: "room" | "doorway" | "block" | "water" | "barrier"}
  | {type: "hour"; hour: number}
  | {type: "weather"; weather: number}
  | {type: "layer"; layer: number | null}
  | {type: "room"; room: number | null; go?: boolean}
  | {type: "tool"; tool: Tool}
  | {type: "viewport"; x: number; y: number; width: number; height: number}
  | ({type: "edit"; id: number} & Edit);

export type Send = (command: Command) => void;
