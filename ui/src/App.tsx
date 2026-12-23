import {useMemo} from "react";

import AssetBrowser, {TABS} from "./AssetBrowser";
import Dock, {TAB_HEIGHT} from "./Dock";
import {useLayout} from "./layout";
import LeaveDialog from "./LeaveDialog";
import MenuBar from "./MenuBar";
import Rooms from "./Rooms";
import SceneTree from "./SceneTree";
import SelectBox from "./SelectBox";
import SidePanel from "./SidePanel";
import Splitter from "./Splitter";
import StatusBar from "./StatusBar";
import Toolbar from "./Toolbar";
import {useEditor} from "./useEditor";
import ViewTools from "./ViewTools";

const SCENE_TABS = [{key: "scene", title: "Scene"}];
const INSPECTOR_TABS = [{key: "inspector", title: "Inspector"}];

const sortedUnique = (values: (number | null)[]) =>
  [...new Set(values)].filter((value) => value !== null).sort((a, b) => a - b);

export default function App() {
  const {
    stage, objects, places, actors, pieces, state, clips, scripts, play, loading, message, leaving, setLeaving, send,
    menus, tab, setTab,
  } = useEditor();
  const layout = useLayout(send);

  const {selected, layer} = state;
  const layers = useMemo(() => sortedUnique(objects.map(({layer: own}) => own)), [objects]);
  const rooms = useMemo(() => sortedUnique(objects.map(({room}) => room)), [objects]);
  const shown = useMemo(
    () => objects.filter(({layer: own}) => layer === null || own === null || own === layer),
    [objects, layer],
  );
  const {left, right, bottom, view} = layout;

  return (
    <div className="app">
      {menus.length > 0 && <MenuBar menus={menus} send={send} />}
      <Toolbar
        stage={stage}
        state={state}
        layers={layers}
        play={play}
        width={layout.width}
        send={send}
      />
      <div className="middle">
        <Dock tabs={SCENE_TABS} style={{width: left}}>
          <SceneTree
            stage={stage}
            objects={shown}
            selected={selected}
            chosen={state.chosen}
            height={view.height - TAB_HEIGHT}
            send={send}
          />
        </Dock>
        <Splitter axis="x" size={left} direction={1} onResize={layout.setLeft} />
        <div className="view">
          <ViewTools state={state} send={send} />
          <Rooms stage={stage} rooms={rooms} shown={state.room} send={send} />
          <SelectBox box={state.box} width={view.width} height={view.height} />
          {loading && <span className="view-note">Loading rooms...</span>}
        </div>
        <Splitter axis="x" size={right} direction={-1} onResize={layout.setRight} />
        <Dock tabs={INSPECTOR_TABS} style={{width: right}}>
          <SidePanel
            stage={stage}
            state={state}
            objects={objects}
            places={places}
            clips={clips}
            scripts={scripts}
            play={play}
            send={send}
          />
        </Dock>
      </div>
      <Splitter axis="y" size={bottom} direction={-1} onResize={layout.setBottom} />
      <Dock tabs={TABS} active={tab} onPick={setTab} style={{height: bottom}}>
        <AssetBrowser
          tab={tab}
          stage={stage}
          places={places}
          actors={actors}
          pieces={pieces}
          width={layout.width}
          height={bottom - TAB_HEIGHT}
          send={send}
        />
      </Dock>
      <StatusBar message={message} />
      {leaving !== null && (
        <LeaveDialog stage={stage} command={leaving} send={send} onClose={() => setLeaving(null)} />
      )}
    </div>
  );
}
