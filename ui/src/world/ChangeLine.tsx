import Icon from "../controls/Icon";
import type {ChangeRow, Send} from "../state/protocol";
import {lookOf, TOLD_COLORS} from "./looks";

const INDENT = 14;

interface Props {
  row: ChangeRow;
  depth: number;
  chosen: boolean;
  send: Send;
}

export default function ChangeLine({row: {id, told, lost, title, kind}, depth, chosen, send}: Props) {
  return (
    <div className={chosen ? "line world-line chosen" : "line world-line"} onClick={() => send({type: "goToChange", id})}>
      {depth > 0 && <div className="tree-guide" style={{width: INDENT}} />}
      <div className="tree-turn" />
      <Icon name={lookOf(kind?.icon).icon} size={13} color={TOLD_COLORS[told]} />
      <span className={told === "removed" ? "line-name quiet" : "line-name"}>{title}</span>
      {lost ? <span className="problem">no longer in the game</span> : <span className="quiet">{told}</span>}
      <div className="grow" />
      <button
        className="link"
        onClick={(event) => {
          event.stopPropagation();
          send({type: "putBack", ids: [id]});
        }}
      >
        {told === "added" ? "Remove" : "Put back"}
      </button>
    </div>
  );
}
