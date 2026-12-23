import Icon from "./Icon";
import {roomTitle} from "./names";
import type {Send} from "./protocol";

interface Props {
  stage: string;
  rooms: number[];
  shown: number | null;
  send: Send;
}

export default function Rooms({stage, rooms, shown, send}: Props) {
  if (rooms.length < 2) return null;
  const at = shown === null ? -1 : rooms.indexOf(shown);
  const step = (by: number) => {
    const next = at < 0 ? 0 : (at + by + rooms.length) % rooms.length;
    send({type: "room", room: rooms[next] ?? null, go: true});
  };
  return (
    <div className="rooms">
      <button className="room-step" onClick={() => step(-1)}>
        <Icon name="back" size={10} />
      </button>
      <span className="room-name">{shown === null ? "All rooms" : roomTitle(stage, shown)}</span>
      <button className="room-step" onClick={() => step(1)}>
        <Icon name="open" size={10} />
      </button>
      <div
        className={shown === null ? "room-all active" : "room-all"}
        onClick={() => send({type: "room", room: shown === null ? (rooms[0] ?? null) : null})}
      >
        All
      </div>
    </div>
  );
}
