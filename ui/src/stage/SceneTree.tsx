import {useMemo} from "react";

import {useFilter} from "../controls/filter";
import FilterBar, {useFilterBar} from "../controls/FilterBar";
import Icon, {COLORS} from "../controls/Icon";
import type {PanelProps} from "../controls/panel";
import Tree from "../controls/Tree";
import type {TreeNode} from "../controls/treeNodes";
import {useLatest} from "../state/store";
import WorldTree from "../world/WorldTree";
import {useOpenPlace} from "./PlacePanel";
import {inVersion, objectKey, SCENE_CHOICES, placeNodes, sceneItems, sceneNodes, sceneText, type SceneItem} from "./sceneItems";

function Marks({node}: {node: TreeNode<SceneItem>}) {
  const item = node.value;
  if (item?.object === undefined) return null;
  return (
    <>
      {item.object.change !== "" && <span className="added">{item.object.change}</span>}
      {item.object.live && <span className="quiet">in game</span>}
      {item.scripted && <Icon name="script" size={11} color={COLORS.quiet} />}
    </>
  );
}

function ObjectTree({height, send}: PanelProps) {
  const {stage, objects: all} = useLatest("scene");
  const {files: models} = useLatest("models");
  const {scripts} = useLatest("files");
  const {selected, selectedIds, layer} = useLatest("state");
  const objects = useMemo(() => inVersion(all, layer), [all, layer]);
  const bar = useFilterBar();
  const items = useMemo(() => sceneItems({stage, objects, models, scripts}), [stage, objects, models, scripts]);
  const filter = useFilter(items, SCENE_CHOICES, sceneText);
  const place = useOpenPlace();
  const nodes = useMemo(
    () => (place === undefined ? sceneNodes(stage, filter.shown) : placeNodes(place.title, filter.shown)),
    [place, stage, filter.shown],
  );
  const keys = useMemo(() => new Set(selectedIds.map(objectKey)), [selectedIds.join()]);

  const pick = ({value}: TreeNode<SceneItem>, adds: boolean) => {
    if (value?.command !== undefined) send(value.command);
    if (value?.object === undefined) return;
    const {id, path} = value.object;
    if (path !== null) send({type: "paths", on: true});
    send({type: "select", id, frame: true, add: adds});
  };

  return (
    <div className="column">
      <FilterBar hint={`Search ${items.length} in this scene`} filter={filter} bar={bar} />
      <Tree
        nodes={nodes}
        shown={selected === null ? null : objectKey(selected.id)}
        marked={keys}
        openAll={filter.active}
        height={height - bar.height}
        onPick={pick}
        extras={(node) => <Marks node={node} />}
      />
    </div>
  );
}

export default function SceneTree(props: PanelProps) {
  const {open: isWorld} = useLatest("world");
  return isWorld ? <WorldTree {...props} /> : <ObjectTree {...props} />;
}
