import music from "../game/music_names.json";
import table from "../game/names.json";
import type {ListedObject, ScriptFile} from "./protocol";

const stages: Record<string, string> = table.stages;
const rooms: Record<string, string> = table.rooms;
const versions: Record<string, Record<string, string>> = table.versions;
const actors: Record<string, string> = table.actors;
const soundNames: Record<string, string> = music;

export const stageTitle = (stage: string) => stages[stage] ?? stage;
export const actorTitle = (name: string) => actors[name] ?? name;
const roomKey = (stage: string, room: number) => `${stage}-R${String(room).padStart(2, "0")}`;

export const versionTitle = (stage: string, room: number | null, version: number) =>
  room === null ? "" : (versions[roomKey(stage, room)]?.[String(version)] ?? "");

export function objectTitle({name, tag, arrival, path, exit}: ListedObject): string {
  if (path !== null) return `Path ${path.path}, point ${path.point + 1} of ${path.count}`;
  if (arrival !== null) return `Arrival point ${arrival}`;
  if (exit === null) return actorTitle(name);
  const kind = tag.startsWith("SC") ? "Exit" : actorTitle(name);
  return `${kind} to ${stageTitle(exit.stage)}`;
}

export function roomTitle(stage: string, room: number | null): string {
  if (room === null) return "Whole stage";
  const name = rooms[roomKey(stage, room)];
  return name === undefined ? `Room ${room}` : `${room}  ${name}`;
}

export const fileStem = (file: string) => file.slice(file.lastIndexOf("/") + 1).replace(/\.\w+$/, "");

export function archiveTitle(archive: string): string {
  const parts = archive.split("/");
  const name = fileStem(archive);
  return archive.startsWith("/res/Stage/") ? `${stageTitle(parts[3])}, ${name}` : name;
}

export const saveName = (file: string) => file.replace(/_linif[a-z]*_/, "_").replace(/_/g, " ");

export const fileTitle = (name: string) => {
  const words = name.replaceAll("_", " ");
  return words.charAt(0).toUpperCase() + words.slice(1);
};

export const soundTitle = (name: string) => soundNames[name] ?? fileTitle(name.replace(/^demo/, "cutscene "));

export const scriptTitle = ({stage, name}: ScriptFile) => {
  if (stage === "") return `Every ${actorTitle(name)}`;
  return name === "stage" ? stageTitle(stage) : name;
};
