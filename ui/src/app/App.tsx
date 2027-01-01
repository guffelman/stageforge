import {useEffect, useState} from "react";

import {PLAYER} from "../courage";
import {useLinkPicking} from "../object/linking";
import TestPhotoDialog from "../play/TestPhotoDialog";
import StartScreen from "../project/StartScreen";
import {openPanel, revealPanel, turnDrawer, useLayouts} from "../state/layouts";
import {useEditorMessages, useLatest, useSend} from "../state/store";
import {DRAWER} from "../state/workspaces";
import Confirm from "./Confirm";
import Dock, {TAB_HEIGHT} from "./Dock";
import Finder from "./Finder";
import MenuBar from "./MenuBar";
import Message from "./Message";
import {usePanels} from "./panels";
import Rail from "./Rail";
import Recovery from "./Recovery";
import StatusBar from "./StatusBar";
import Toolbar from "./Toolbar";
import Workspace from "./Workspace";

const MENU_BAR = 26;
const TOOLBAR = 44;
const STATUS = 26;
const RAIL = 60;
const DRAWER_HEIGHT = 220;

function useWindowSize() {
  const [size, setSize] = useState({width: window.innerWidth, height: window.innerHeight});
  useEffect(() => {
    const resized = () => setSize({width: window.innerWidth, height: window.innerHeight});
    window.addEventListener("resize", resized);
    return () => window.removeEventListener("resize", resized);
  }, []);
  return size;
}

function useFollowSelection() {
  const {selected} = useLatest("state");
  const {connected} = useLatest("live");
  const id = selected?.id;
  const panel = selected?.name === PLAYER && connected ? "link" : "inspector";
  useEffect(() => {
    if (id !== undefined) revealPanel(panel);
  }, [id, panel]);
  const {model} = useLatest("model");
  const isModelOpen = model !== null;
  useEffect(() => {
    if (isModelOpen) openPanel("inspector");
  }, [isModelOpen]);
}

export default function App() {
  useEditorMessages();
  const send = useSend();
  useLinkPicking(send);
  useFollowSelection();
  const {menus} = useLatest("menus");
  const {drawer, finding} = useLayouts();
  const start = useLatest("start");
  const panels = usePanels();
  const {width, height} = useWindowSize();
  const top = TOOLBAR + (menus.length > 0 ? MENU_BAR : 0);
  const low = drawer === null ? undefined : panels.get(drawer);
  const whole = {x: RAIL, y: top, width: width - RAIL, height: height - top - STATUS - (low === undefined ? 0 : DRAWER_HEIGHT)};
  if (start?.first) {
    return (
      <div className="app">
        {menus.length > 0 && <MenuBar send={send} />}
        <div className="filler" />
        <div className="status">
          <Message />
        </div>
        <StartScreen send={send} />
      </div>
    );
  }
  return (
    <div className="app">
      {menus.length > 0 && <MenuBar send={send} />}
      <Toolbar send={send} />
      <Rail top={top} bottom={STATUS} />
      <div className="filler" />
      <Workspace whole={whole} send={send} />
      {low !== undefined && (
        <Dock tabs={DRAWER.flatMap((key) => panels.get(key) ?? [])} active={low.key} onPick={turnDrawer} onClose={() => turnDrawer(low.key)} style={{height: DRAWER_HEIGHT, marginLeft: RAIL}}>
          <low.Panel width={width - RAIL} height={DRAWER_HEIGHT - TAB_HEIGHT} send={send} />
        </Dock>
      )}
      <StatusBar />
      <StartScreen send={send} />
      <TestPhotoDialog send={send} />
      <Recovery send={send} />
      <Confirm send={send} />
      {finding && <Finder send={send} />}
    </div>
  );
}
