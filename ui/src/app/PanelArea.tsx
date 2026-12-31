import {useState} from "react";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import type {Panel} from "../controls/panel";
import type {Box} from "../state/areaBoxes";
import {closePanel, leaveVisit, revealPanel} from "../state/layouts";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import type {Area} from "../state/workspaces";
import AddPanel from "./AddPanel";
import {TAB_HEIGHT} from "./Dock";
import {usePanels} from "./panels";

const RAISED = 11;

interface TabProps {
  panel: Panel;
  active: boolean;
  marked: boolean;
  onDrag: (event: {clientX: number; clientY: number}) => void;
  onOver: (panel?: string) => void;
  onPick: () => void;
  onClose: () => void;
}

function PanelTab({panel: {key, title, icon}, active, marked, onDrag, onOver, onPick, onClose}: TabProps) {
  return (
    <div
      className={active ? "tab active" : "tab"}
      onPointerDown={onDrag}
      onPointerEnter={() => onOver(key)}
      onPointerLeave={() => onOver()}
      onClick={onPick}
    >
      <Icon name={icon} size={13} color={active ? COLORS.white : COLORS.quiet} />
      <span>{title}</span>
      {marked && <div className="tab-dot" />}
      {active && (
        <div
          className="tab-close"
          onPointerDown={(event) => event.stopPropagation()}
          onClick={(event) => {
            event.stopPropagation();
            onClose();
          }}
        >
          <Icon name="close" size={8} color={COLORS.quiet} />
        </div>
      )}
    </div>
  );
}

interface Props {
  area: Area;
  box: Box;
  tabs: string[];
  visit?: string;
  shown?: string;
  onDrag: (panel: string, event: {clientX: number; clientY: number}) => void;
  onOver: (panel?: string) => void;
  send: Send;
}

const tabHeight = (tabs: string[]) => (tabs.length === 1 && tabs[0] === "view" ? 0 : TAB_HEIGHT);

export function innerBox({x, y, width, height}: Box, tabs: string[]): Box {
  const top = tabHeight(tabs);
  return {x, y: y + top, width, height: height - top};
}

export default function PanelArea({area, box, tabs, visit, shown = "", onDrag, onOver, send}: Props) {
  const {scriptUnsaved} = useLatest("state");
  const [adding, setAdding] = useState(false);
  const panels = usePanels();
  const active = panels.get(shown);
  const {x: left, y: top, width, height} = box;
  const inner = innerBox(box, tabs);
  return (
    <div className={shown === "view" ? "area see-through" : "area"} style={{zIndex: adding ? RAISED : 1, left, top, width, height}}>
      {inner.height < height && (
        <div className="tabs">
          {tabs.flatMap((key) => panels.get(key) ?? []).map((panel) => (
            <PanelTab
              key={panel.key}
              panel={panel}
              active={panel === active}
              marked={panel.key === "script" && scriptUnsaved}
              onDrag={(event) => onDrag(panel.key, event)}
              onOver={onOver}
              onPick={() => revealPanel(panel.key)}
              onClose={() => (panel.key === visit ? leaveVisit() : closePanel(panel.key))}
            />
          ))}
          <AddPanel area={area} open={adding} onOpen={setAdding} />
        </div>
      )}
      {active === undefined ? (
        <Empty icon="assets" text="Drag a panel here, or add one with +" height={inner.height} />
      ) : (
        <active.Panel width={width} height={inner.height} send={send} />
      )}
    </div>
  );
}
