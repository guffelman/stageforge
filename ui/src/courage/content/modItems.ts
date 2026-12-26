import {uses} from "../../../game/item_uses.json";
import table from "../../../game/own_items.json";
import type {Option} from "../../controls/Picker";
import {freeName, nameOf} from "../../luau/scriptNames";
import type {ModItem, ProjectAsset, ScriptFile} from "../../state/protocol";
import {USES} from "../names";
import {ITEM_OPTIONS} from "../settings";

export const ITEMS_TAB = "items";
export const itemPlace = (number: number) => `${ITEMS_TAB}/${number}`;

const LOOKS_LIKE = 61;
export const DRAWN: Option = {key: "", title: "Drawn from the model"};

export const lookChange = (item: ModItem, part: "model" | "picture", key: string): Partial<ModItem> => {
  const look = ITEM_OPTIONS.some((game) => game.key === key) ? Number(key) : key;
  if (part === "picture") return {picture: look};
  if (typeof look === "string" && item.picture === item.model) return {model: look, picture: DRAWN.key};
  if (typeof look === "number" && item.picture === DRAWN.key) return {model: look, picture: look};
  return {model: look};
};

export const lookOptions = (assets: ProjectAsset[], kind: ProjectAsset["kind"]): Option[] => [
  ...assets.filter((asset) => asset.kind === kind).map(({path}) => ({key: path, title: path, note: "yours"})),
  ...ITEM_OPTIONS,
];

const NO_USE: Option = {key: "", title: "Nothing, it stays in the bag"};
const READY_USES: Option[] = uses.map(({name, title}) => ({key: name, title}));

const PLUGIN_USES = /^plugins\/([^/]+)\/uses$/;

const pluginUses = (scripts: ScriptFile[]): Option[] =>
  scripts.flatMap(({stage, name}) => {
    const plugin = PLUGIN_USES.exec(stage)?.[1];
    return plugin ? [{key: `${plugin}/${name}`, title: name, note: plugin}] : [];
  });

const ownUses = (scripts: ScriptFile[]) => scripts.filter(({stage}) => stage === USES).map(({name}) => name);

export const isOwnUse = (scripts: ScriptFile[], name: string) => ownUses(scripts).includes(name);

export const useOptions = (scripts: ScriptFile[]): Option[] => [
  NO_USE,
  ...ownUses(scripts).map((name) => ({key: name, title: name, note: "yours"})),
  ...pluginUses(scripts),
  ...READY_USES,
];

export const useNote = (name: string) => uses.find((use) => use.name === name)?.note;

export const newUseName = (scripts: ScriptFile[], title: string) =>
  freeName([...ownUses(scripts), ...READY_USES.map(({key}) => key)], nameOf(title, "use"));

const keyFor = (items: ModItem[], name: string) =>
  freeName(
    items.map(({key}) => key),
    nameOf(name, "item"),
  );

export function newItem(items: ModItem[], name: string): ModItem | null {
  const number = table.numbers.find((free) => items.every((item) => item.number !== free));
  if (number === undefined) return null;
  return {
    name,
    key: keyFor(items, name),
    number,
    found: `You got the {red}${name}{plain}!`,
    text: "",
    model: LOOKS_LIKE,
    picture: LOOKS_LIKE,
    action: "",
    value: 0,
    use: "",
    used: {action: "", value: 0},
  };
}
