import {Fragment, useEffect, useMemo, useState} from "react";

import Empty from "../controls/Empty";
import {useFilter, type Choice} from "../controls/filter";
import FilterBar, {useFilterBar} from "../controls/FilterBar";
import Icon, {COLORS} from "../controls/Icon";
import NameButton from "../controls/NameButton";
import type {PanelProps} from "../controls/panel";
import TileGrid, {type Tile} from "../controls/TileGrid";
import Tree from "../controls/Tree";
import {parentsOf} from "../controls/treeNodes";
import {useGoTo, useLatest} from "../state/store";
import AssetDetails from "./AssetDetails";
import {allAssets, findFolder, folderNodes, type Asset, type AssetKind, type Folder} from "./assets";
import {useAssetDrag} from "./useAssetDrag";
import {useAssets} from "./useAssets";
import {usePlaceWord} from "../stage/placeWord";

const TREE_WIDTH = 240;
const DETAILS_WIDTH = 250;
const TREE_TOP = 4;
const CHOICES_HEIGHT = 58;

const KINDS: Record<AssetKind, {title: string; color: string}> = {
  stage: {title: "Stages", color: COLORS.stage},
  actor: {title: "Actors", color: COLORS.actor},
  model: {title: "Models", color: COLORS.door},
  picture: {title: "Pictures", color: COLORS.water},
  motion: {title: "Animations", color: COLORS.path},
  sound: {title: "Music", color: COLORS.area},
  noise: {title: "Sound effects", color: COLORS.path},
  piece: {title: "Scenery", color: COLORS.chest},
  shape: {title: "Basics", color: COLORS.arrival},
  effect: {title: "Effects", color: COLORS.water},
  script: {title: "Scripts", color: COLORS.area},
  shader: {title: "Shaders", color: COLORS.light},
  pack: {title: "Texture packs", color: COLORS.water},
  prefab: {title: "Prefabs", color: COLORS.actor},
};

interface Entry extends Tile {
  folder?: Folder;
  asset?: Asset;
}

const textOf = ({title, code, note}: Asset) => `${title} ${code} ${note}`;
const assetEntry = (asset: Asset): Entry => ({...asset, note: asset.code || asset.note, asset});
const folderEntry = (folder: Folder): Entry => ({...folder, note: String(allAssets(folder).length), folder});

export default function AssetBrowser({width, height, send}: PanelProps) {
  const place = useLatest("folder");
  const roots = useAssets();
  const goTo = useGoTo();
  const {one} = usePlaceWord();
  const {stage, objects} = useLatest("scene");
  const placed = useMemo(() => new Set(objects.map(({name}) => name)), [objects]);
  const [picked, setPicked] = useState<string | null>(null);
  const bar = useFilterBar(CHOICES_HEIGHT);
  const {held, grab} = useAssetDrag(send);
  const nodes = useMemo(() => folderNodes(roots), [roots]);
  const folder = useMemo(() => findFolder(roots, place) ?? roots[0], [roots, place]);
  const inside = useMemo(() => (folder === undefined ? [] : allAssets(folder)), [folder]);
  const choices = useMemo(
    (): Choice<Asset>[] => [
      ...(Object.keys(KINDS) as AssetKind[]).map((kind) => ({key: kind, ...KINDS[kind], test: (asset: Asset) => asset.kind === kind})),
      {key: "placed", title: `In this ${one}`, color: COLORS.white, test: ({kind, code}) => kind === "actor" && placed.has(code)},
      {key: "own", title: "Changed or yours", color: COLORS.path, test: ({own}) => own === true},
    ],
    [placed, one],
  );
  const filter = useFilter(inside, choices, textOf);
  useEffect(filter.clear, [stage]);
  const asset = useMemo(() => inside.find(({key}) => key === picked) ?? null, [inside, picked]);
  if (folder === undefined) return null;

  const above = parentsOf(nodes, folder.key) ?? [];
  const flat = filter.active || folder.showsAll === true;
  const tiles = flat ? filter.shown.map(assetEntry) : [...folder.folders.map(folderEntry), ...folder.assets.map(assetEntry)];
  const gridWidth = width - TREE_WIDTH - (asset === null ? 0 : DETAILS_WIDTH);
  return (
    <div className="browser">
      <div className="browser-tree" style={{width: TREE_WIDTH}}>
        <Tree
          nodes={nodes}
          shown={folder.key}
          marked={new Set([folder.key])}
          height={height - TREE_TOP}
          onPick={({key}) => goTo(key)}
        />
      </div>
      <div className="column" style={{width: gridWidth}}>
        <div className="browser-head">
          <div className="crumbs">
            <Icon name={folder.icon} size={13} color={folder.color} />
            {above.map(({key, title}) => (
              <Fragment key={key}>
                <span className="crumb" onClick={() => goTo(key)}>{title}</span>
                <Icon name="open" size={8} color={COLORS.faint} />
              </Fragment>
            ))}
            <span className="crumb here">{folder.title}</span>
          </div>
          <div className="grow">
            <FilterBar hint={`Search ${inside.length} in ${folder.title}`} filter={filter} bar={bar} />
          </div>
          {folder.path !== undefined && (
            <NameButton
              icon="folder"
              title="New folder"
              hint="Name of the folder"
              onName={(name) => send({type: "addFolder", parent: folder.path ?? "", name})}
            />
          )}
          {folder.actions?.map(({title, icon, command}) => (
            <button key={title} className="action" onClick={() => send(command)}>
              <Icon name={icon} size={12} />
              <span>{title}</span>
            </button>
          ))}
        </div>
        <TileGrid
          key={folder.key}
          tiles={tiles}
          marked={picked}
          current={`stage ${stage}`}
          width={gridWidth}
          height={height - bar.height}
          empty={
            <Empty
              icon={folder.icon}
              text={filter.active ? "Nothing here matches" : "Nothing here yet"}
              height={height - bar.height}
            />
          }
          onPick={(entry) => (entry.folder ? goTo(entry.folder.key) : setPicked(entry.key))}
          onGrab={({asset: grabbed}, event) => grabbed && grab(grabbed, event)}
          onUse={({asset: used}) => used?.actions[0] && send(used.actions[0].command)}
        />
      </div>
      {held !== null && <div className="tip" style={{left: held.x, top: held.y}}>{held.title}</div>}
      {asset !== null && <AssetDetails asset={asset} height={height} send={send} />}
    </div>
  );
}
