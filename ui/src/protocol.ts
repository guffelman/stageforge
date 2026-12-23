export type Triple = [number, number, number];
export type Tool = "move" | "turn" | "scale";

export interface ListedObject {
  id: number;
  name: string;
  tag: string;
  room: number | null;
  script: string;
}

export interface SceneObject extends ListedObject {
  params: string;
  position: Triple;
  angle: Triple;
  setId: number;
  scale: Triple | null;
  model: string;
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
  uses: number;
  stages: string[];
}

export interface EditorState {
  selected: SceneObject | null;
  tool: Tool;
  snapping: boolean;
  speed: number;
  hour: number;
  layer: number | null;
  room: number | null;
  canUndo: boolean;
  canRedo: boolean;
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

export type Event =
  | {type: "stages"; names: string[]; own: string[]}
  | {type: "actors"; actors: Actor[]}
  | {type: "scene"; stage: string; objects: ListedObject[]}
  | ({type: "state"} & EditorState)
  | ({type: "clips"} & Clips)
  | {type: "scripts"; names: string[]}
  | ({type: "play"} & Play)
  | {type: "loading"; active: boolean}
  | ({type: "message"} & Message);

export type Edit = Partial<Omit<SceneObject, "id" | "tag" | "room">> & {live?: boolean};

export type Command =
  | {type: "ready" | "create" | "import" | "remove" | "duplicate" | "undo" | "redo" | "save" | "ground"}
  | {type: "animate" | "replaceClip" | "makeDefault" | "restoreClip" | "newScript" | "stageScript" | "showMod"}
  | {type: "playGame" | "stopGame" | "chooseGame"}
  | {type: "framework"; id: string}
  | {type: "play"; archive: string; file: string}
  | {type: "setScript" | "openScript" | "chooseMotion"; name: string}
  | {type: "snap"; on: boolean}
  | {type: "open"; stage: string}
  | {type: "select"; id: number; frame?: boolean}
  | {type: "add"; name: string}
  | {type: "hour"; hour: number}
  | {type: "layer"; layer: number | null}
  | {type: "room"; room: number | null; go?: boolean}
  | {type: "tool"; tool: Tool}
  | {type: "viewport"; x: number; y: number; width: number; height: number}
  | ({type: "edit"; id: number} & Edit);

export type Send = (command: Command) => void;
