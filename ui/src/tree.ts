import {KIND_NAMES, KINDS} from "./kinds";
import {objectTitle, roomTitle} from "./names";
import type {Kind, ListedObject} from "./protocol";

export type Row =
  | {type: "group"; key: string; title: string; depth: number; count: number; open: boolean}
  | {type: "object"; key: string; object: ListedObject};

const roomKey = (room: number | null) => `room ${room ?? "stage"}`;
export const kindKey = (room: number | null, kind: Kind) => `${roomKey(room)} ${kind}`;

export function filterObjects(objects: ListedObject[], search: string): ListedObject[] {
  const words = search.trim().toLowerCase();
  if (words === "") return objects;
  return objects.filter((object) => `${object.name} ${objectTitle(object)}`.toLowerCase().includes(words));
}

function kindRows(room: number | null, objects: ListedObject[], isOpen: (key: string) => boolean): Row[] {
  return KINDS.flatMap((kind): Row[] => {
    const list = objects.filter((object) => object.kind === kind);
    if (list.length === 0) return [];
    const key = kindKey(room, kind);
    const open = isOpen(key);
    const rows = open ? list.map((object): Row => ({type: "object", key: String(object.id), object})) : [];
    return [{type: "group", key, title: KIND_NAMES[kind].many, depth: 1, count: list.length, open}, ...rows];
  });
}

export function treeRows(
  stage: string,
  objects: ListedObject[],
  opened: ReadonlySet<string>,
  openAll: boolean,
): Row[] {
  const rooms = [...Map.groupBy(objects, ({room}) => room)].sort(([a], [b]) => (a ?? -1) - (b ?? -1));
  return rooms.flatMap(([room, list]): Row[] => {
    const key = roomKey(room);
    const open = openAll || !opened.has(`closed ${key}`);
    const rows = open ? kindRows(room, list, (kind) => openAll || opened.has(kind)) : [];
    return [{type: "group", key, title: roomTitle(stage, room), depth: 0, count: list.length, open}, ...rows];
  });
}
