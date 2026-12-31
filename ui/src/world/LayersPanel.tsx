import {useState} from "react";

import Icon, {COLORS, iconNamed} from "../controls/Icon";
import List from "../controls/List";
import OnOff from "../controls/OnOff";
import type {PanelProps} from "../controls/panel";
import {usePages} from "../state/pages";
import type {Send, WorldLayer} from "../state/protocol";
import {useLatest} from "../state/store";
import {colorOf, farAway} from "./looks";

const ROW = 30;
const LIST_HEAD = 30;
const LEAST = 120;

function noteOf({on, count, reading, problem}: WorldLayer): string {
  if (!on || problem !== "") return "";
  return reading && count === 0 ? "Reading" : `${count.toLocaleString()} near`;
}

function Near({layer, height, send}: {layer: WorldLayer; height: number; send: Send}) {
  const {shape} = useLatest("shape");
  const rows = usePages("shapes", {layer: layer.layer}, send);
  const color = colorOf(layer.color);
  return (
    <>
      <div className="line stage-heading layer-heading">{`Near you: ${layer.title}`}</div>
      <List items={rows} height={height - LIST_HEAD} keyOf={({id}) => id}>
        {({layer: of, id, title, distance}) => (
          <div
            className={shape?.layer === of && shape.id === id ? "line layer-line chosen" : "line layer-line"}
            onClick={() => send({type: "selectShape", layer: of, id})}
            onDoubleClick={() => send({type: "selectShape", layer: of, id, go: true})}
          >
            <Icon name={iconNamed(layer.icon, "layers")} size={12} color={color} />
            <span className="line-name">{title}</span>
            <div className="grow" />
            <span className="quiet">{farAway(distance)}</span>
          </div>
        )}
      </List>
    </>
  );
}

export default function LayersPanel({height, send}: PanelProps) {
  const {layers} = useLatest("layers");
  const {shape} = useLatest("shape");
  const [opened, setOpened] = useState<number | null>(null);
  const shown = layers.find(({layer, on}) => on && layer === (opened ?? shape?.layer)) ?? layers.find(({on}) => on);
  const listHeight = Math.min(layers.length * ROW, height - LEAST);
  return (
    <div className="column">
      <List items={layers} row={ROW} height={listHeight} keyOf={({layer}) => layer}>
        {(each) => {
          const {layer, title, icon, color, on, problem} = each;
          return (
            <div className={each === shown ? "line layer-row chosen" : "line layer-row"} onClick={() => setOpened(layer)}>
              <Icon name={iconNamed(icon, "layers")} size={14} color={on ? colorOf(color) : COLORS.faint} />
              <span className="line-name">{title}</span>
              <div className="grow" />
              {problem !== "" ? <span className="line-name problem">{problem}</span> : <span className="quiet">{noteOf(each)}</span>}
              <div onClick={(event) => event.stopPropagation()}>
                <OnOff
                  on={on}
                  onChange={(next) => {
                    send({type: "turnLayer", layer, on: next});
                    if (next) setOpened(layer);
                  }}
                />
              </div>
            </div>
          );
        }}
      </List>
      {shown === undefined ? (
        <span className="note layer-note">Turn on a layer to see it in the view and on the map. Click a point, line or area to see what it is</span>
      ) : (
        <Near layer={shown} height={height - listHeight} send={send} />
      )}
    </div>
  );
}
