import type {Action, Asset, AssetKind, Folder} from "./assets";
import {basicAsset, folderOf, modelAsset, pieceAsset, stageAsset} from "./gameAssets";
import {GROUPS} from "./groups";
import {COLORS, type IconName} from "./Icon";
import {fileStem, scriptTitle, stageTitle} from "./names";
import type {GameFile, Piece, ProjectAsset, ProjectFiles, ScriptFile} from "./protocol";

const LOOKS: Record<ProjectAsset["kind"], {icon: IconName; color: string; use: string}> = {
  model: {icon: "piece", color: COLORS.stage, use: "Use"},
  picture: {icon: "picture", color: COLORS.water, use: "Use for the open picture"},
  motion: {icon: "motion", color: COLORS.path, use: "Use for the chosen animation"},
};

const SHAPES = [
  basicAsset("shape land", "Land", "to shape and paint", "stage", COLORS.stage, {type: "addLand"}),
  basicAsset("shape block", "Block", "stand on it", "actor", COLORS.stage, {type: "addShape", shape: "block"}),
  basicAsset("shape water", "Water", "swim in it", "water", COLORS.water, {type: "addShape", shape: "water"}),
  basicAsset("shape barrier", "Invisible barrier", "nothing passes", "solid", COLORS.remove, {type: "addShape", shape: "barrier"}),
  basicAsset("shape light", "Light and sky", "one for a stage", "light", COLORS.light, {type: "addLight"}),
];

const parentOf = (path: string) => path.slice(0, Math.max(0, path.lastIndexOf("/")));
const lastPart = (path: string) => path.slice(path.lastIndexOf("/") + 1);

function fileAsset({path, kind}: ProjectAsset): Asset {
  const {icon, color, use} = LOOKS[kind];
  return {
    key: `asset ${path}`,
    title: fileStem(path),
    code: lastPart(path),
    note: "",
    kind,
    icon,
    color,
    own: true,
    actions: [
      {title: use, icon: "add", command: {type: "useAsset", path}},
      {title: "Show the file", icon: "folder", command: {type: "showAsset", path}},
    ],
  };
}

const fileActions = (path: string): Action[] => [
  {title: "Add files...", icon: "add", command: {type: "addAssets", folder: path}},
  {title: "Show folder", icon: "folder", command: {type: "showAsset", path}},
];

function ownFolders(files: Pick<ProjectFiles, "folders" | "assets">, parent: string): Folder[] {
  return files.folders
    .filter((path) => parentOf(path) === parent)
    .map((path) => ({
      ...folderOf(`custom/files/${path}`, lastPart(path), filesIn(files.assets, path), ownFolders(files, path)),
      color: COLORS.chest,
      path,
      actions: fileActions(path),
    }));
}

const filesIn = (assets: ProjectAsset[], folder: string) => assets.filter(({path}) => parentOf(path) === folder).map(fileAsset);

export interface CustomSources {
  own: string[];
  inMod: string[];
  pieces: Piece[];
  models: GameFile[];
  changed: ReadonlySet<string>;
  files: ProjectFiles;
}

export function customFolder({own, inMod, pieces, models, changed, files}: CustomSources): Folder {
  const newStage: Action = {title: "New stage", icon: "add", command: {type: "create"}};
  const changedFiles = models.filter(({archive, file}) => changed.has(`${archive}/${file}`));
  return {
    ...folderOf("custom", "Custom", filesIn(files.assets, ""), [
      {...folderOf("custom/stages", "Stages", own.map((name) => stageAsset(name, true, inMod.includes(name)))), actions: [newStage]},
      folderOf("custom/shapes", "Shapes", SHAPES),
      folderOf("custom/pieces", "Pieces you kept", pieces.filter((piece) => piece.own).map(pieceAsset)),
      folderOf("custom/changed", "Changed models", changedFiles.map((file) => modelAsset(file, true))),
      ...ownFolders(files, ""),
    ]),
    icon: "project",
    color: COLORS.path,
    path: "",
    actions: fileActions(""),
  };
}

function scriptAsset({stage, name}: ScriptFile): Asset {
  const every = stage === "";
  return {
    key: `script ${stage}/${name}`,
    title: scriptTitle({stage, name}),
    code: every ? name : stage,
    note: every ? "in all stages" : stageTitle(stage),
    kind: "script" satisfies AssetKind,
    icon: "script",
    color: GROUPS.scripts.color,
    own: true,
    actions: [{title: "Edit", icon: "edit", command: {type: "openScript", stage, name}}],
  };
}

export function scriptsFolder(scripts: ScriptFile[]): Folder {
  const byStage = Map.groupBy(scripts, ({stage}) => stage);
  const folders = [...byStage].map(([stage, own]) =>
    folderOf(`scripts/${stage}`, stage === "" ? "Every actor of a kind" : stageTitle(stage), own.map(scriptAsset)),
  );
  return {
    ...folderOf("scripts", "Scripts", [], folders),
    icon: "script",
    color: GROUPS.scripts.color,
    showsAll: true,
    actions: [{title: "Script of this stage", icon: "script", command: {type: "stageScript"}}],
  };
}


