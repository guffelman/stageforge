import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import Popover from "../controls/Popover";
import Search from "../controls/Search";
import type {Send, Triple} from "../state/protocol";
import {usePages} from "../state/pages";
import {useLatest} from "../state/store";

const LIST_HEIGHT = 330;

function readPosition(text: string): Triple | null {
  const numbers = text.split(/[\s,;]+/).filter((part) => part !== "").map(Number);
  if (!numbers.every(Number.isFinite)) return null;
  const [x, y, z] = numbers;
  return numbers.length === 3 && x !== undefined && y !== undefined && z !== undefined ? [x, y, z] : null;
}

function Spots({close, send}: {close: () => void; send: Send}) {
  const {spots, groups, axes} = useLatest("world");
  const {place, area} = useLatest("eye");
  const [words, setWords] = useState("");
  const [group, setGroup] = useState("");
  const typed = readPosition(words);
  const rows = usePages("spots", {words: typed === null ? words : "", group}, send);
  return (
    <Popover className="menu-items jump-list" onClose={close}>
      <Search hint={`Search ${spots.toLocaleString()} spots, or type ${axes.join(", ")}`} value={words} onChange={setWords} />
      {groups.length > 1 && (
        <div className="jump-groups">
          {["", ...groups].map((name) => (
            <div key={name} className={name === group ? "chip on" : "chip"} onClick={() => setGroup(name)}>
              <span>{name === "" ? "All" : name}</span>
            </div>
          ))}
        </div>
      )}
      {typed !== null && (
        <button
          className="action"
          onClick={() => {
            close();
            send({type: "goToPoint", numbers: typed});
          }}
        >
          <Icon name="arrival" size={12} />
          <span>{`Go to ${typed.join(", ")}`}</span>
        </button>
      )}
      <List items={rows} height={LIST_HEIGHT} keyOf={({spot}) => spot}>
        {({spot, title, group: from, place: at}) => (
          <div
            className="line jump-line"
            onClick={() => {
              close();
              send({type: "goToSpot", spot});
            }}
          >
            <Icon name="arrival" size={12} color={COLORS.arrival} />
            <span className="line-name">{title}</span>
            {from !== "" && <span className="quiet">{from}</span>}
            <div className="grow" />
            <span className="quiet">{at}</span>
          </div>
        )}
      </List>
      {rows.ready && rows.total === 0 && <span className="note">No spot has this name</span>}
      {place !== "" && <span className="quiet jump-here">{`You are at ${area === "" ? place : area}`}</span>}
    </Popover>
  );
}

export default function JumpPicker({send}: {send: Send}) {
  const {open: isWorld, target, canGoBack, canGoForward} = useLatest("world");
  const [open, setOpen] = useState(false);
  if (!isWorld) return null;
  return (
    <div className="jump">
      <button className="tool-button" disabled={!canGoBack} onClick={() => send({type: "goBack"})}>
        <Icon name="back" size={12} color={canGoBack ? COLORS.text : COLORS.faint} />
      </button>
      <button className="tool-button" disabled={!canGoForward} onClick={() => send({type: "goForward"})}>
        <Icon name="open" size={12} color={canGoForward ? COLORS.text : COLORS.faint} />
      </button>
      {target === null ? (
        <button className={open ? "tool-text open" : "tool-text"} onClick={() => setOpen(!open)}>
          <Icon name="arrival" size={14} color={COLORS.arrival} />
          <span>Jump to</span>
          <Icon name="closed" size={9} color={COLORS.quiet} />
        </button>
      ) : (
        <button className="tool-text" onClick={() => send({type: "stayHere"})}>
          <span className="stage-name">{`Going to ${target}`}</span>
          <Icon name="close" size={10} color={COLORS.quiet} />
        </button>
      )}
      {open && <Spots close={() => setOpen(false)} send={send} />}
    </div>
  );
}
