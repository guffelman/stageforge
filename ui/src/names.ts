import table from "../../data/names.json";

const stages: Record<string, string> = table.stages;
const rooms: Record<string, string> = table.rooms;
const versions: Record<string, Record<string, string>> = table.versions;
const actors: Record<string, string> = table.actors;

export const stageTitle = (stage: string) => stages[stage] ?? stage;
export const actorTitle = (name: string) => actors[name] ?? name;
const roomKey = (stage: string, room: number) => `${stage}-R${String(room).padStart(2, "0")}`;

export const versionTitle = (stage: string, room: number | null, version: number) =>
  room === null ? "" : (versions[roomKey(stage, room)]?.[String(version)] ?? "");

export const withCode = (title: string, code: string) => (title === code ? code : `${title} (${code})`);

export function roomTitle(stage: string, room: number | null): string {
  if (room === null) return "Whole stage";
  const name = rooms[roomKey(stage, room)];
  return name === undefined ? `Room ${room}` : `${room}  ${name}`;
}
