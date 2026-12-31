import {useEffect, useRef, useState} from "react";

import {followPointer} from "../controls/drag";
import Icon, {COLORS} from "../controls/Icon";
import Splitter from "../controls/Splitter";
import {areaBoxes, type Box, dropBoxes, fitSizes, isIn, splitterPlace} from "../state/areaBoxes";
import {movePanel, resizeSide, useLayouts} from "../state/layouts";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {type Area, AREAS, type Side} from "../state/workspaces";
import PanelArea, {innerBox} from "./PanelArea";
import {usePanels} from "./panels";

const DRAG_START = 6;
const NOWHERE: Box = {x: 0, y: 0, width: 1, height: 1};
const SIDES: Side[] = ["left", "right", "bottom"];

interface Dragged {
  panel: string;
  x: number;
  y: number;
}

function useShownAreas() {
  const {workspace, layout, visits} = useLayouts();
  const {connected} = useLatest("live");
  const {areas, open} = layout[workspace];
  const panels = usePanels();
  const visit = visits[workspace];
  return (area: Area) => {
    const tabs = areas[area].filter((key) => panels.has(key) && (key !== "link" || connected));
    if (area === "bottom" && visit !== undefined && panels.has(visit)) return {tabs: [...tabs, visit], visit, shown: visit};
    return {tabs, shown: tabs.find((key) => key === open[area]) ?? tabs[0]};
  };
}

export function useShowsView() {
  const shownIn = useShownAreas();
  return AREAS.some((area) => shownIn(area).shown === "view");
}

function useViewport(box: Box | undefined, send: Send) {
  const {x, y, width, height} = box ?? NOWHERE;
  useEffect(() => send({type: "viewport", x, y, width, height}), [send, x, y, width, height]);
}

export default function Workspace({whole, send}: {whole: Box; send: Send}) {
  const {workspace, layout} = useLayouts();
  const shownIn = useShownAreas();
  const panels = usePanels();
  const [dragged, setDragged] = useState<Dragged | null>(null);
  const over = useRef<string | undefined>(undefined);
  const filled = (area: Area) => shownIn(area).shown !== undefined;
  const has = {left: filled("left"), right: filled("right"), bottom: filled("bottom")};
  const sizes = fitSizes(whole, layout[workspace].sizes);
  const boxes = areaBoxes(whole, sizes, has);
  const drops = dropBoxes(whole, boxes, has);
  const dropAt = (at: Dragged) => [...SIDES, "center" as const].find((area) => isIn(drops[area], at));

  const viewArea = AREAS.find((area) => shownIn(area).shown === "view");
  useViewport(viewArea && innerBox(boxes[viewArea], shownIn(viewArea).tabs), send);

  const drag = (panel: string, event: {clientX: number; clientY: number}) => {
    let at: Dragged | null = null;
    followPointer(
      event,
      (dx, dy) => {
        if (at === null && Math.abs(dx) + Math.abs(dy) < DRAG_START) return;
        at = {panel, x: event.clientX + dx, y: event.clientY + dy};
        setDragged(at);
      },
      () => {
        setDragged(null);
        const area = at === null ? undefined : dropAt(at);
        if (area !== undefined && over.current !== panel) movePanel(panel, area, over.current);
      },
    );
  };
  const target = dragged === null ? undefined : dropAt(dragged);
  const moving = dragged === null ? undefined : panels.get(dragged.panel);

  return (
    <>
      {AREAS.filter((area) => area === "center" || has[area]).map((area) => (
        <PanelArea
          key={area}
          area={area}
          box={boxes[area]}
          {...shownIn(area)}
          onDrag={drag}
          onOver={(panel) => {
            over.current = panel;
          }}
          send={send}
        />
      ))}
      {SIDES.filter((side) => has[side]).map((side) => (
        <div key={side} className="splitter-place" style={splitterPlace(side, boxes[side])}>
          <Splitter
            axis={side === "bottom" ? "y" : "x"}
            size={sizes[side]}
            direction={side === "left" ? 1 : -1}
            onResize={(size) => resizeSide(side, size)}
          />
        </div>
      ))}
      {dragged !== null &&
        AREAS.map((area) => {
          const {x, y, width, height} = drops[area];
          return <div key={area} className={area === target ? "drop target" : "drop"} style={{left: x, top: y, width, height}} />;
        })}
      {dragged !== null && moving !== undefined && (
        <div className="tab dragged" style={{left: dragged.x + 10, top: dragged.y + 10}}>
          <Icon name={moving.icon} size={13} color={COLORS.white} />
          <span>{moving.title}</span>
        </div>
      )}
    </>
  );
}
