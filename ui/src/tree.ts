import {KIND_NAMES, KINDS, kindOf, type Kind} from "./kinds";
import {objectTitle, roomTitle} from "./names";
import type {ListedObject} from "./protocol";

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

export function treeRows(
  stage: string,
  objects: ListedObject[],
  opened: ReadonlySet<string>,
  openAll: boolean,
): Row[] {
  const rooms = new Map<number | null, Map<Kind, ListedObject[]>>();
  for (const object of objects) {
    const kinds = rooms.get(object.room) ?? new Map<Kind, ListedObject[]>();
    rooms.set(object.room, kinds);
    const kind = kindOf(object);
    const list = kinds.get(kind);
    if (list === undefined) kinds.set(kind, [object]);
    else list.push(object);
  }
  const rows: Row[] = [];
  const order = [...rooms].sort(([a], [b]) => (a ?? -1) - (b ?? -1));
  for (const [room, kinds] of order) {
    const key = roomKey(room);
    const open = openAll || !opened.has(`closed ${key}`);
    const count = [...kinds.values()].reduce((sum, list) => sum + list.length, 0);
    rows.push({type: "group", key, title: roomTitle(stage, room), depth: 0, count, open});
    if (!open) continue;
    for (const kind of KINDS) {
      const list = kinds.get(kind);
      if (list === undefined) continue;
      const groupKey = kindKey(room, kind);
      const groupOpen = openAll || opened.has(groupKey);
      rows.push({
        type: "group",
        key: groupKey,
        title: KIND_NAMES[kind],
        depth: 1,
        count: list.length,
        open: groupOpen,
      });
      if (!groupOpen) continue;
      for (const object of list) rows.push({type: "object", key: String(object.id), object});
    }
  }
  return rows;
}
