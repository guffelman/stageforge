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

export type Kind = "spawn" | "exit" | "actor" | "door" | "chest" | "area" | "model" | "numberedExit" | "light";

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
  arrival: number | null;
  exit: Exit | null;
}

export interface SceneObject extends ListedObject {
  position: Triple;
  scale: Triple | null;
  model: string;
  use: ModelUse;
  light: StageLight | null;
}

export interface Places {
  stages: string[];
  own: string[];
  arrivals: Record<string, Arrival[]>;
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
  motions: string[];
  motion: string;
}

export interface Actor {
  name: string;
  kind: Kind;
  uses: number;
}

export type Tab = "stages" | "basics" | "pieces" | "actors";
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

export interface EditorState {
  mode: Mode;
  canPick: boolean;
  canShape: boolean;
  land: LandBrush;
  pickedParts: number;
  selected: SceneObject | null;
  chosen: number[];
  box: {left: number; top: number; width: number; height: number} | null;
  tool: Tool;
  hour: number;
  time: number;
  layer: number | null;
  room: number | null;
  solids: boolean;
  unsaved: boolean;
}

export interface Play {
  state: "stopped" | "starting" | "playing" | "stopping";
  framework: string;
  frameworks: {id: string; title: string}[];
  program: string;
  problems: string[];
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
  | {type: "show"; tab: Tab}
  | {type: "confirm"; command: LeaveCommand}
  | {type: "menus"; menus: Menu[]}
  | {type: "stages"; names: string[]; own: string[]}
  | {type: "actors"; actors: Actor[]}
  | {type: "pieces"; pieces: Piece[]}
  | {type: "scene"; stage: string; objects: ListedObject[]}
  | ({type: "state"} & EditorState)
  | ({type: "clips"} & Clips)
  | {type: "scripts"; names: string[]}
  | {type: "arrivals"; stage: string; arrivals: Arrival[]}
  | ({type: "play"} & Play)
  | {type: "loading"; active: boolean}
  | ({type: "message"} & Message);

export type Edit = Partial<Omit<SceneObject, "id" | "kind" | "tag" | "row" | "layer" | "room" | "placed" | "arrival">> & {live?: boolean};

export type LeaveCommand = ({type: "open"; stage: string} | {type: "create" | "follow" | "quit"}) & {save?: boolean};

export type Command =
  | {type: "selectAll" | "copy" | "paste" | "frame" | "deselect"}
  | {type: "show"; tab: Tab}
  | {type: "ready" | "import" | "remove" | "duplicate" | "undo" | "redo" | "save" | "ground"}
  | {type: "animate" | "replaceClip" | "makeDefault" | "restoreClip" | "newScript" | "stageScript" | "showMod"}
  | {type: "addExit" | "addArrival" | "addLand" | "addLight" | "addWeather" | "clearPiece"}
  | {type: "takeSky"; stage: string}
  | {type: "mode"; mode: Mode}
  | {type: "keepPiece" | "addPiece" | "removePiece"; title: string}
  | ({type: "brush"} & Partial<Pick<LandBrush, "kind" | "paint" | "radius" | "strength">>)
  | {type: "resizeBrush"; by: number}
  | {type: "arrivals"; stage: string}
  | {type: "playGame" | "stopGame" | "chooseGame"}
  | {type: "framework"; id: string}
  | {type: "play"; archive: string; file: string}
  | {type: "setScript" | "openScript" | "chooseMotion"; name: string}
  | {type: "snap" | "solids"; on?: boolean}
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
