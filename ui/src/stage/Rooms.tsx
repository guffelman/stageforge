import {useMemo} from "react";

import Icon from "../controls/Icon";
import {roomTitle} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {numbersOf} from "./sceneItems";

export function useHasRooms() {
  const {objects} = useLatest("scene");
  return useMemo(() => objects.some(({room}) => room !== null), [objects]);
}

export default function Rooms({send}: {send: Send}) {
  const {stage, objects} = useLatest("scene");
  const {room: shown} = useLatest("state");
  const rooms = useMemo(() => numbersOf(objects, "room"), [objects]);
  if (rooms.length < 2) return null;
  const at = shown === null ? -1 : rooms.indexOf(shown);
  const step = (by: number) => {
    const next = at < 0 ? 0 : (at + by + rooms.length) % rooms.length;
    send({type: "room", room: rooms[next] ?? null, go: true});
  };
  const arrow = (icon: "back" | "open", by: number) => (
    <button className="view-button narrow" onClick={() => step(by)}>
      <Icon name={icon} size={10} />
    </button>
  );
  return (
    <div className="view-group">
      {arrow("back", -1)}
      <span className="room-name">{shown === null ? "All rooms" : roomTitle(stage, shown)}</span>
      {arrow("open", 1)}
      <button
        className={shown === null ? "view-word active" : "view-word"}
        onClick={() => send({type: "room", room: shown === null ? (rooms[0] ?? null) : null})}
      >
        All
      </button>
    </div>
  );
}
