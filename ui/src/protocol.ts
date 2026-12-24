export type Triple = [number, number, number];
export type Tool = "move" | "turn" | "scale";

export interface Arrival {
  room: number;
  spawn: number;
}

export interface Exit extends Arrival {
  stage: string;
  hour: number;
  layer: number;
  fade: number;
  fadeSpeed: number;
}

export type Kind = "spawn" | "exit" | "actor" | "door" | "chest" | "area" | "model" | "numberedExit" | "light" | "pathPoint";

export type ModelUse = "solid" | "shown" | "water" | "barrier";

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

export interface StageLight {
  sky: string;
  parts: DayPart[];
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
  placed: boolean;
  live: boolean;
  arrival: number | null;
  path: {path: number; point: number; count: number; closed: boolean} | null;
  exit: Exit | null;
}

export interface SceneObject extends ListedObject {
  position: Triple;
  scale: Triple | null;
  modelFiles: GameFile[];
  model: string;
  use: ModelUse;
  light: StageLight | null;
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

export interface OpenScript extends ScriptFile {
  shader: boolean;
  text: string;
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
  scripts: ScriptFile[];
  shaders: ShaderFile[];
  packs: TexturePack[];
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
export type Mode = "edit" | "pieces" | "land";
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
  pictures: ModelPicture[];
  materials: ModelMaterial[];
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
  problem: string;
}

export interface EditorState {
  mode: Mode;
  canPick: boolean;
  canShape: boolean;
  land: LandBrush;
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

export interface Play {
  state: "stopped" | "starting" | "playing" | "stopping";
  framework: string;
  frameworks: {id: string; title: string}[];
  program: string;
  problems: string[];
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

export type CameraMode = "free" | "follow" | "game" | "steer";

export interface Live {
  connected: boolean;
  here: boolean;
  stage: string;
  camera: CameraMode;
  frozen: boolean;
  canKeep: boolean;
}

export interface Project {
  name: string;
  id: string;
  author: string;
  version: string;
  folder: string;
  stages: string[];
}

export interface RecentProject {
  name: string;
  path: string;
  there: boolean;
}

export interface Message {
  text: string;
  failed: boolean;
}

export interface Menu {
  title: string;
  items: {title: string; command: Command | null; keys: string; enabled: boolean; checked: boolean}[];
}

export type Event =
  | {type: "show"; tab: string}
  | {type: "showSaves"}
  | ({type: "confirm"} & Question)
  | {type: "menus"; menus: Menu[]}
  | ({type: "project"} & Project)
  | {type: "recent"; projects: RecentProject[] | null; first: boolean}
  | {type: "stages"; names: string[]; own: string[]}
  | {type: "actors"; actors: Actor[]}
  | {type: "pieces"; pieces: Piece[]}
  | {type: "models"; files: GameFile[]}
  | {type: "model"; model: ModelDetails | null; changed: string[]}
  | {type: "sounds"; names: string[]}
  | {type: "sound"; sound: OpenSound | null; changed: string[]}
  | {type: "heard"; at: number | null}
  | {type: "scene"; stage: string; objects: ListedObject[]}
  | ({type: "state"} & EditorState)
  | ({type: "clips"} & Clips)
  | ({type: "files"} & ProjectFiles)
  | {type: "script"; script: OpenScript | null}
  | {type: "arrivals"; stage: string; arrivals: Arrival[]}
  | ({type: "play"} & Play)
  | ({type: "live"} & Live)
  | {type: "player"; status: PlayerStatus | null}
  | {type: "options"; groups: OptionGroup[]}
  | {type: "flags"; flags: GameFlags | null}
  | {type: "fields"; fields: LiveFields | null}
  | ({type: "saves"} & Saves)
  | {type: "log"; lines: LogLine[]}
  | {type: "loading"; active: boolean}
  | ({type: "message"} & Message);

export type Edit = Partial<Omit<SceneObject, "id" | "kind" | "tag" | "row" | "layer" | "room" | "placed" | "arrival" | "path" | "live">> & {preview?: boolean};

export type SwitchCommand = {type: "openProject" | "createProject" | "copyProject"; path: string; save?: boolean; sure?: boolean};

export type GameCommand =
  | {type: "playGame" | "stopGame" | "quit"; sure?: boolean; move?: boolean; save?: boolean}
  | SwitchCommand;

export type Question =
  | {reason: "unsaved"; command: LeaveCommand}
  | {reason: "running"; command: GameCommand};

export type LeaveCommand =
  | (({type: "open"; stage: string} | {type: "create" | "follow" | "quit"}) & {save?: boolean})
  | SwitchCommand;

export type Command =
  | {type: "selectAll" | "copy" | "paste" | "frame" | "deselect"}
  | {type: "show"; tab: string}
  | {type: "ready" | "import" | "remove" | "duplicate" | "undo" | "redo" | "save" | "ground"}
  | {type: "animate" | "replaceClip" | "makeDefault" | "restoreDefault" | "restoreClip" | "newScript" | "stageScript" | "showMod"}
  | {type: "addExit" | "addArrival" | "addLand" | "addLight" | "addWeather" | "clearPiece"}
  | {type: "takeSky"; stage: string}
  | {type: "mode"; mode: Mode}
  | {type: "keepPiece" | "addPiece" | "removePiece"; title: string}
  | ({type: "brush"} & Partial<Pick<LandBrush, "kind" | "paint" | "radius" | "strength">>)
  | {type: "resizeBrush"; by: number}
  | {type: "arrivals"; stage: string}
  | {type: "chooseGame" | "chooseSave" | "addSaves" | "findSaves" | "showSaves"}
  | {type: "removeSaves"; folder: string}
  | {type: "runCode"; code: string}
  | ({type: "openModel"} & GameFile)
  | {type: "closeModel" | "editModel" | "loadModel" | "restoreModel"}
  | {type: "editPicture" | "loadPicture" | "restorePicture" | "restoreMaterial"; name: string}
  | {type: "material"; name: string; alpha?: AlphaMode; doubleSided?: boolean; colors?: Record<string, string>}
  | {type: "openSound"; name: string}
  | {type: "loadSound" | "exportSound" | "restoreSound" | "stopSound"}
  | {type: "playSound"; at: number}
  | ({type: "editSound"} & Partial<SoundEdit>)
  | {type: "setNumber"; name: string; value: number}
  | {type: "setItem"; slot: number; item: number}
  | {type: "transform"}
  | {type: "setOption"; id: string; value: OptionValue}
  | {type: "setFlag"; flag: number; on: boolean}
  | {type: "setSwitch"; number: number; room: number; on: boolean}
  | {type: "setField"; name: string; value: string}
  | {type: "useSave"; file?: string; slot?: number}
  | {type: "newProject" | "chooseProject" | "chooseProjectFolder" | "recentProjects" | "saveProjectAs"}
  | {type: "showProject" | "leaveOut"}
  | ({type: "editProject"} & Partial<Pick<Project, "name" | "author" | "version">>)
  | {type: "tab"; tab: string}
  | GameCommand
  | {type: "framework"; id: string}
  | {type: "connectGame" | "placePlayer" | "keepPlace"}
  | {type: "liveCamera"; camera: CameraMode}
  | {type: "freeze"; on: boolean}
  | {type: "play"; archive: string; file: string}
  | {type: "setScript" | "actorScript" | "chooseMotion"; name: string}
  | ({type: "openScript"} & ScriptFile)
  | {type: "editScript"; text: string}
  | {type: "newShader"; title: string; text: string}
  | {type: "addPack"}
  | {type: "turnPack"; name: string; on: boolean}
  | {type: "raisePack"; name: string}
  | {type: "showPack"; name: string}
  | {type: "openShader"; name: string}
  | {type: "turnShader"; name: string; on: boolean}
  | {type: "saveScript" | "closeScript" | "openScriptOutside"}
  | {type: "addAssets"; folder: string}
  | {type: "addFolder"; parent: string; name: string}
  | {type: "useAsset" | "showAsset"; path: string}
  | {type: "snap" | "solids" | "paths"; on?: boolean}
  | LeaveCommand
  | {type: "select"; id: number; frame?: boolean; add?: boolean}
  | {type: "add"; name: string}
  | {type: "addShape"; shape: "block" | "water" | "barrier"}
  | {type: "hour"; hour: number}
  | {type: "layer"; layer: number | null}
  | {type: "room"; room: number | null; go?: boolean}
  | {type: "tool"; tool: Tool}
  | {type: "viewport"; x: number; y: number; width: number; height: number}
  | ({type: "edit"; id: number} & Edit);

export type Send = (command: Command) => void;
