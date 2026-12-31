import materialEffects from "../../game/material_effects.json";
import readyPieces from "../../game/ready_pieces.json";
import looks from "../../game/shader_looks.json";
import type {Action, Asset, Folder} from "../assets/assets";
import {COLORS, type IconName} from "../controls/Icon";
import type {Actor, Command, GameFile, OwnEffect, Piece} from "../state/protocol";
import {EFFECT_KINDS, EFFECTS, type Effect, effectNumber} from "./effects";
import {ACTOR_GROUPS, type GroupKey, groupOf, GROUPS} from "./groups";
import {actorTitle, archiveTitle, fileStem, soundTitle, stageTitle} from "./names";
import {gameSoundName, SOUND_EFFECTS, SOUND_GROUPS, type SoundEffect, soundKey} from "./soundEffects";

export const SHADER_LOOKS = looks;
export const MATERIAL_EFFECTS = materialEffects;

const COMMON = [
  "tboxA0", "tboxB0", "item", "carry00", "carry02", "carry04", "candlL2", "fireWd2", "stone", "stoneB", "Pumpkin",
  "Obj_kn2", "SwAreaS", "AND_SW2", "EvtArea", "ClearB", "E_oc", "E_rd", "E_dn", "E_hb", "E_ba", "E_sm2", "E_yd", "Ni",
  "Npc_ne", "Cow",
];

const STAGE_GROUPS = [
  {key: "outdoors", title: "Outdoors", start: "F_"},
  {key: "dungeons", title: "Dungeons", start: "D_MN"},
  {key: "caves", title: "Caves", start: "D_SB"},
  {key: "interiors", title: "Interiors", start: "R_"},
  {key: "other", title: "Others", start: ""},
];

const LINK_ARCHIVES = new Set(["Alink", "Kmdl", "Bmdl", "Zmdl", "Mmdl", "Wmdl", "CWShd", "SWShd", "HyShd", "AlAnm"]);
const STAGE_ARCHIVES = "/res/Stage/";
const OBJECT_ARCHIVES = "/res/Object/";

export const placing = (command: Command): Action => ({title: "Place in the scene", icon: "add", command, places: true});

export const folderOf = (key: string, title: string, assets: Asset[], folders: Folder[] = []): Folder => ({
  key,
  title,
  icon: "folder",
  color: COLORS.quiet,
  assets,
  folders,
});

export const basicAsset = (key: string, title: string, note: string, icon: IconName, color: string, command: Command): Asset => ({
  key,
  title,
  code: "",
  note,
  kind: "shape",
  icon,
  color,
  actions: [placing(command)],
});

const LINKS = [
  basicAsset("basic exit", "Exit", "walk into it", "exit", COLORS.exit, {type: "addExit"}),
  basicAsset("basic arrival", "Arrival point", "where Link appears", "arrival", COLORS.arrival, {type: "addArrival"}),
  basicAsset("basic weather", "Weather", "rain, snow, mist", "weather", COLORS.water, {type: "addWeather"}),
];

const readyAssets = (pieces: typeof readyPieces) =>
  pieces.map(({name, title, note, group}) => {
    const {icon, color} = GROUPS[group as GroupKey];
    return basicAsset(`ready ${name}`, title, note, icon, color, {type: "addReady", name});
  });

const isPerson = ({group}: {group: string}) => group === "people";
const DUNGEON = readyAssets(readyPieces.filter((piece) => !isPerson(piece)));
const CHARACTERS = readyAssets(readyPieces.filter(isPerson));

export const ownEffectAsset = ({number, name}: OwnEffect): Asset => ({
  ...basicAsset(`effect ${number}`, name, "", GROUPS.weather.icon, GROUPS.weather.color, {type: "addEffect", number}),
  kind: "effect",
  own: true,
});

const effectAsset = (effect: Effect): Asset => ({
  key: `effect ${effect.code}`,
  title: effect.title,
  code: effect.code,
  note: effect.loops ? "" : "a short burst",
  kind: "effect",
  icon: GROUPS.weather.icon,
  color: GROUPS.weather.color,
  actions: [placing({type: "addEffect", number: effectNumber(effect)})],
});

const EFFECT_FOLDERS = Object.entries(EFFECT_KINDS).map(([kind, title]) =>
  folderOf(`game/effects/${kind}`, title, EFFECTS.filter((effect) => effect.kind === kind).map(effectAsset)),
);

export function stageAsset(name: string, own: boolean, inMod: boolean): Asset {
  return {
    key: `stage ${name}`,
    title: own ? name : stageTitle(name),
    code: name,
    note: inMod ? "in the mod" : "",
    kind: "stage",
    icon: "stage",
    color: COLORS.stage,
    own: own || inMod,
    actions: [{title: "Open", icon: "open", command: {type: "open", stage: name}}],
  };
}

function actorAsset(actor: Actor, scripted: boolean): Asset {
  const {name, kind, uses, models} = actor;
  const {icon, color} = GROUPS[groupOf(name, kind)];
  const [model] = models;
  return {
    key: `actor ${name}`,
    title: actorTitle(name),
    code: name,
    note: uses > 0 ? `placed ${uses} times in the game` : "",
    kind: "actor",
    icon,
    color,
    uses,
    models,
    own: scripted,
    actions: [
      placing({type: "add", name}),
      ...(model === undefined ? [] : [{title: "Open model", icon: "edit" as const, command: {type: "openModel" as const, ...model}}]),
      {title: scripted ? "Edit script of every one" : "Script every one", icon: "script", command: {type: "actorScript", name}},
    ],
  };
}

export const isPictureFile = (file: string) => file.endsWith(".bti");

export function modelAsset({archive, file}: GameFile, changed: boolean): Asset {
  const isPicture = isPictureFile(file);
  const color = isPicture ? COLORS.water : COLORS.actor;
  return {
    key: `file ${archive}/${file}`,
    title: fileStem(file),
    code: archiveTitle(archive),
    note: changed ? "changed" : "",
    kind: isPicture ? "picture" : "model",
    icon: isPicture ? "picture" : "actor",
    color: changed ? COLORS.path : color,
    own: changed,
    actions: [{title: "Open", icon: "open", command: {type: "openModel", archive, file}}],
  };
}

export const soundAsset = (name: string, changed: boolean): Asset => ({
  key: `sound ${name}`,
  title: soundTitle(name),
  code: name,
  note: changed ? "changed" : "",
  kind: "sound",
  icon: "sound",
  color: changed ? COLORS.path : COLORS.area,
  own: changed,
  actions: [{title: "Open", icon: "open", command: {type: "openSound", name}}],
});

const noiseAsset = (name: string, title: string, code: string, note: string, changed: boolean): Asset => ({
  key: `sound ${name}`,
  title,
  code,
  note,
  kind: "noise",
  icon: "sound",
  color: changed ? COLORS.path : COLORS.area,
  own: changed,
  actions: [{title: "Open", icon: "open", command: {type: "openSound", name}}],
});

export const ownSoundAsset = (name: string) => noiseAsset(name, soundKey(name), "", "", true);

export function gameSoundAsset({number, title, code, repeats}: SoundEffect, changed: ReadonlySet<string>): Asset {
  const name = gameSoundName(number);
  const isChanged = changed.has(name);
  const note = repeats ? "repeats" : "";
  return noiseAsset(name, title, code, isChanged ? "changed" : note, isChanged);
}

const soundFolders = (changed: ReadonlySet<string>) =>
  Object.entries(SOUND_GROUPS).map(([kind, title]) =>
    folderOf(`game/sounds/${kind}`, title, SOUND_EFFECTS.filter((sound) => sound.kind === kind).map((sound) => gameSoundAsset(sound, changed))),
  );

export const pieceAsset = ({title, stage, own, picture}: Piece): Asset => ({
  key: `piece ${title}`,
  title,
  code: "",
  note: stageTitle(stage),
  kind: "piece",
  icon: "piece",
  color: COLORS.stage,
  own,
  picture,
  actions: [placing({type: "addPiece", title})],
  remove: own ? {type: "removePiece", title} : undefined,
});

function stageFolders(stages: string[], inMod: string[]): Folder[] {
  const groups = Map.groupBy(stages, (name) => STAGE_GROUPS.find(({start}) => name.startsWith(start)));
  return STAGE_GROUPS.flatMap((group) => {
    const names = groups.get(group) ?? [];
    return names.length === 0
      ? []
      : [folderOf(`game/stages/${group.key}`, group.title, names.map((name) => stageAsset(name, false, inMod.includes(name))))];
  });
}

function actorFolders(actors: Actor[], scripted: ReadonlySet<string>): Folder[] {
  const groups = Map.groupBy(actors, ({name, kind}) => groupOf(name, kind));
  return ACTOR_GROUPS.flatMap((group) => {
    const {title, icon, color} = GROUPS[group];
    const assets = (groups.get(group) ?? []).map((actor) => actorAsset(actor, scripted.has(actor.name)));
    assets.sort((a, b) => a.title.localeCompare(b.title));
    return assets.length === 0 ? [] : [{key: `game/actors/${group}`, title, icon, color, assets, folders: []}];
  });
}

function namesOfArchives(actors: Actor[]): Map<string, string> {
  const users = [...actors].sort((a, b) => a.uses - b.uses);
  return new Map(users.flatMap(({name, models}) => models.map(({archive}): [string, string] => [archive, actorTitle(name)])));
}

function archiveFolders(files: GameFile[], actors: Actor[], changed: ReadonlySet<string>): Folder[] {
  const titles = namesOfArchives(actors);
  const byArchive = Map.groupBy(files, ({archive}) => archive);
  const folders = [...byArchive].map(([archive, own]): Folder => {
    const code = fileStem(archive);
    const title = titles.get(archive) ?? code;
    const assets = own.map((file) => modelAsset(file, changed.has(`${file.archive}/${file.file}`)));
    return {...folderOf(`game/models/${archive}`, title, assets), code: title === code ? undefined : code};
  });
  return folders.sort((a, b) => a.title.localeCompare(b.title));
}

function modelFolders(files: GameFile[], actors: Actor[], changed: ReadonlySet<string>): Folder[] {
  const isLink = ({archive}: GameFile) => LINK_ARCHIVES.has(fileStem(archive));
  const groups = Map.groupBy(files, (file) => {
    if (isLink(file)) return "link";
    if (file.archive.startsWith(STAGE_ARCHIVES)) return "stages";
    return file.archive.startsWith(OBJECT_ARCHIVES) ? "objects" : "other";
  });
  const byStage = Map.groupBy(groups.get("stages") ?? [], ({archive}) => archive.slice(STAGE_ARCHIVES.length).split("/")[0] ?? "");
  const stages = [...byStage].map(([stage, own]): Folder => ({
    ...folderOf(`game/models/stage/${stage}`, stageTitle(stage), own.map((file) => modelAsset(file, changed.has(`${file.archive}/${file.file}`)))),
    code: stage,
  }));
  const group = (key: string, title: string, folders: Folder[]) =>
    folders.length === 0 ? [] : [folderOf(`game/models/${key}`, title, [], folders)];
  const archives = (key: "link" | "objects" | "other") => archiveFolders(groups.get(key) ?? [], actors, changed);
  return [
    ...group("link", "Link", archives("link")),
    ...group("objects", "Actors and objects", archives("objects")),
    ...group("stages", "Stages", stages.sort((a, b) => a.title.localeCompare(b.title))),
    ...group("other", "Others", archives("other")),
  ];
}

export interface GameSources {
  stages: string[];
  inMod: string[];
  actors: Actor[];
  scripted: ReadonlySet<string>;
  pieces: Piece[];
  models: GameFile[];
  changed: ReadonlySet<string>;
  sounds: string[];
  changedSounds: string[];
}

export function gameFolder({stages, inMod, actors, scripted, pieces, models, changed, sounds, changedSounds}: GameSources): Folder {
  const known = new Map(actors.map((actor) => [actor.name, actor]));
  const common = COMMON.flatMap((name) => known.get(name) ?? []).map((actor) => actorAsset(actor, scripted.has(actor.name)));
  return {
    ...folderOf("game", "Game", [], [
      folderOf("game/basics", "Basics", [...LINKS, ...common]),
      folderOf("game/ready", "Dungeon pieces", DUNGEON),
      folderOf("game/people", "Characters", CHARACTERS),
      folderOf("game/effects", "Effects", [], EFFECT_FOLDERS),
      folderOf("game/stages", "Stages", [], stageFolders(stages, inMod)),
      folderOf("game/actors", "Actors", [], actorFolders(actors, scripted)),
      folderOf("game/models", "Models and pictures", [], modelFolders(models, actors, changed)),
      folderOf("game/music", "Music", sounds.map((name) => soundAsset(name, changedSounds.includes(name)))),
      folderOf("game/sounds", "Sound effects", [], soundFolders(new Set(changedSounds))),
      folderOf("game/pieces", "Scenery", pieces.filter(({own}) => !own).map(pieceAsset)),
    ]),
    icon: "game",
    color: COLORS.chest,
  };
}
