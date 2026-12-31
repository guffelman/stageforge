import type {IconName} from "../controls/Icon";
import type {TreeNode} from "../controls/treeNodes";
import type {Command, GameFile} from "../state/protocol";

export type AssetKind = "stage" | "actor" | "model" | "picture" | "motion" | "sound" | "noise" | "piece" | "shape" | "effect" | "script" | "shader" | "pack" | "prefab";

export interface Action {
  title: string;
  icon: IconName;
  command: Command;
  places?: boolean;
}

export interface Asset {
  key: string;
  title: string;
  code: string;
  note: string;
  kind: AssetKind;
  icon: IconName;
  color: string;
  actions: Action[];
  own?: boolean;
  picture?: string | null;
  uses?: number;
  models?: GameFile[];
  remove?: Command;
}

export interface Folder {
  key: string;
  title: string;
  code?: string;
  icon: IconName;
  color: string;
  folders: Folder[];
  assets: Asset[];
  showsAll?: boolean;
  actions?: Action[];
  path?: string;
}

const everyAsset = ({folders, assets}: Folder): Asset[] => [...assets, ...folders.flatMap(everyAsset)];

export const allAssets = (folder: Folder): Asset[] => [...new Map(everyAsset(folder).map((asset) => [asset.key, asset])).values()];

export function findFolder(folders: Folder[], key: string): Folder | null {
  for (const folder of folders) {
    const found = folder.key === key ? folder : findFolder(folder.folders, key);
    if (found !== null) return found;
  }
  return null;
}

export const folderNodes = (folders: Folder[], depth = 0): TreeNode<Folder>[] =>
  folders.map((folder) => ({
    key: folder.key,
    title: folder.title,
    code: folder.code,
    icon: folder.icon,
    color: folder.color,
    count: allAssets(folder).length,
    startsOpen: depth === 0,
    value: folder,
    children: folderNodes(folder.folders, depth + 1),
  }));
