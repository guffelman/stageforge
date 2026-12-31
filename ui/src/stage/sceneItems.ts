import type {Choice} from "../controls/filter";
import {COLORS} from "../controls/Icon";
import type {TreeNode} from "../controls/treeNodes";
import {fileStem, GROUP_KEYS, type GroupKey, groupOf, GROUPS, isPictureFile, objectTitle, roomTitle, scriptTitle, stageTitle} from "../courage";
import type {Command, GameFile, ListedObject, ScriptFile} from "../state/protocol";

const FEWEST_ALIKE = 3;

export interface SceneItem {
  key: string;
  title: string;
  code: string;
  room: number | null;
  group: GroupKey;
  series: string;
  object?: ListedObject;
  command?: Command;
  scripted: boolean;
}

export const objectKey = (id: number) => `object ${id}`;

function objectItem(object: ListedObject, scripted: ReadonlySet<string>): SceneItem {
  const {id, name, room, kind, script, exit, arrival, path} = object;
  const title = objectTitle(object);
  const isActor = exit === null && arrival === null && path === null;
  return {
    key: objectKey(id),
    title: path === null ? title : `Point ${path.point + 1}`,
    code: isActor && title !== name ? name : "",
    room,
    group: groupOf(name, kind),
    series: path === null ? title : `Path ${path.path}`,
    object,
    scripted: script !== "" || scripted.has(name),
  };
}

function fileItem(stage: string, {archive, file}: GameFile): SceneItem {
  const room = /\/R(\d+)_\d+\.arc$/.exec(archive);
  const title = fileStem(file);
  return {
    key: `file ${archive}/${file}`,
    title,
    code: file.slice(file.lastIndexOf("/") + 1),
    room: room === null ? null : Number(room[1]),
    group: "files",
    series: `${stage} ${title}`,
    command: {type: "openModel", archive, file},
    scripted: false,
  };
}

function scriptItem({stage, name}: ScriptFile): SceneItem {
  return {
    key: `script ${stage}/${name}`,
    title: scriptTitle({stage, name}),
    code: "",
    room: null,
    group: "scripts",
    series: name,
    command: {type: "openScript", stage, name},
    scripted: true,
  };
}

export interface SceneSources {
  stage: string;
  objects: ListedObject[];
  models: GameFile[];
  scripts: ScriptFile[];
}

export function sceneItems({stage, objects, models, scripts}: SceneSources): SceneItem[] {
  const every = new Set(scripts.filter((script) => script.stage === "").map(({name}) => name));
  const present = new Set(objects.map(({name}) => name));
  return [
    ...scripts.filter((script) => script.stage === stage || (script.stage === "" && present.has(script.name))).map(scriptItem),
    ...objects.map((object) => objectItem(object, every)),
    ...models.filter(({archive, file}) => archive.startsWith(`/res/Stage/${stage}/`) && !isPictureFile(file)).map((file) => fileItem(stage, file)),
  ];
}

export const sceneText = ({title, code, series}: SceneItem) => `${title} ${code} ${series}`;

export const SCENE_CHOICES: Choice<SceneItem>[] = [
  {key: "yours", title: "Added or changed by you", color: COLORS.chest, test: ({object}) => object !== undefined && object.change !== ""},
  {key: "scripted", title: "With a script", color: COLORS.white, test: ({scripted}) => scripted},
  {key: "live", title: "Only in the game", color: COLORS.path, test: ({object}) => object?.live === true},
  ...GROUP_KEYS.map((key) => ({key, title: GROUPS[key].title, color: GROUPS[key].color, test: ({group}: SceneItem) => group === key})),
];

function itemNode(item: SceneItem): TreeNode<SceneItem> {
  const {icon, color} = GROUPS[item.group];
  return {key: item.key, title: item.title, code: item.code || undefined, icon, color, value: item};
}

function seriesNodes(key: string, items: SceneItem[]): TreeNode<SceneItem>[] {
  return [...Map.groupBy(items, ({series}) => series)].flatMap(([series, alike]) => {
    const [first] = alike;
    const nodes = alike.map(itemNode);
    if (first === undefined || (alike.length < FEWEST_ALIKE && first.group !== "paths")) return nodes;
    const {icon, color} = GROUPS[first.group];
    const isPath = first.group === "paths";
    return [{
      key: `${key} ${series}`,
      title: series,
      code: isPath ? undefined : first.code || undefined,
      icon,
      color,
      count: alike.length,
      children: isPath ? nodes : nodes.map((node, index) => ({...node, title: `${first.title} ${index + 1}`, code: undefined})),
    }];
  });
}

function groupNodes(key: string, items: SceneItem[]): TreeNode<SceneItem>[] {
  const groups = Map.groupBy(items, ({group}) => group);
  return GROUP_KEYS.flatMap((group) => {
    const own = groups.get(group);
    if (own === undefined) return [];
    if (group === "player") return own.map(itemNode);
    const {title, icon, color} = GROUPS[group];
    return [{key: `${key} ${group}`, title, icon, color, count: own.length, children: seriesNodes(`${key} ${group}`, own)}];
  });
}

export function placeNodes(title: string, items: SceneItem[]): TreeNode<SceneItem>[] {
  return [{key: "stage", title, icon: "stage", color: COLORS.stage, count: items.length, startsOpen: true, children: groupNodes("place", items)}];
}

export function sceneNodes(stage: string, items: SceneItem[]): TreeNode<SceneItem>[] {
  if (stage === "") return [];
  const hasRooms = items.some(({room}) => room !== null);
  const rooms = [...Map.groupBy(items, ({room}) => room)].sort(([a], [b]) => (a ?? -1) - (b ?? -1));
  return [{
    key: "stage",
    title: stageTitle(stage),
    code: stageTitle(stage) === stage ? undefined : stage,
    icon: "stage",
    color: COLORS.stage,
    count: items.length,
    startsOpen: true,
    children: !hasRooms ? groupNodes("place", items) : rooms.map(([room, own]) => ({
      key: `room ${room ?? "stage"}`,
      title: roomTitle(stage, room),
      icon: room === null ? "project" : "folder",
      color: room === null ? COLORS.path : COLORS.quiet,
      count: own.length,
      startsOpen: true,
      children: groupNodes(`room ${room ?? "stage"}`, own),
    })),
  }];
}

export function numbersOf(objects: ListedObject[], field: "layer" | "room"): number[] {
  const numbers = objects.map((object) => object[field]).filter((value) => value !== null);
  return [...new Set(numbers)].sort((a, b) => a - b);
}

export const inVersion = (objects: ListedObject[], version: number | null) =>
  objects.filter(({layer}) => version === null || layer === null || layer === version);
