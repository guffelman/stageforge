import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import {
  deleteLayout,
  isChanged,
  openWorkspace,
  resetLayout,
  resetWorkspace,
  saveLayout,
  setFinding,
  STANDARD,
  switchLayout,
  useLayouts,
} from "../state/layouts";
import {panelsOf, WORKSPACES} from "../state/workspaces";
import {usePanels} from "./panels";

const LONGEST = 30;

function Item({title, mark = false, note = "", onPick}: {title: string; mark?: boolean; note?: string; onPick: () => void}) {
  return (
    <div className="menu-item" onClick={onPick}>
      <span className="menu-mark">{mark ? "\u2713" : ""}</span>
      <span className="line-name">{title}</span>
      <div className="grow" />
      <span className="quiet">{note}</span>
    </div>
  );
}

function LayoutMenu({onClose}: {onClose: () => void}) {
  const {name, saved, workspace} = useLayouts();
  const [draft, setDraft] = useState("");
  const changed = isChanged();
  const names = [STANDARD, ...Object.keys(saved)];
  const wanted = draft.trim();
  const isTaken = names.includes(wanted);
  const pick = (action: () => void) => () => {
    action();
    onClose();
  };
  return (
    <Popover className="menu-items layouts" onClose={onClose}>
      {names.map((each) => (
        <Item
          key={each}
          title={each}
          mark={each === name}
          note={each === name && changed ? "changed" : ""}
          onPick={pick(() => each !== name && switchLayout(each))}
        />
      ))}
      <div className="menu-line" />
      {changed && name !== STANDARD && <Item title={`Save changes to ${name}`} onPick={pick(() => saveLayout(name))} />}
      {changed && <Item title={`Put ${WORKSPACES.find(({key}) => key === workspace)?.title} back`} onPick={pick(resetWorkspace)} />}
      {changed && <Item title="Put everything back" onPick={pick(resetLayout)} />}
      {name !== STANDARD && <Item title={`Delete ${name}`} onPick={pick(deleteLayout)} />}
      <div className="layout-name">
        <input className="input" placeholder="Save as a new layout" value={draft} onChange={(event) => setDraft(event.target.value.slice(0, LONGEST))} />
        <button className="action" disabled={wanted === "" || isTaken} onClick={pick(() => saveLayout(wanted))}>Save</button>
      </div>
      {isTaken && <span className="layout-note quiet">There is already a layout with that name</span>}
    </Popover>
  );
}

export default function Rail({top, bottom}: {top: number; bottom: number}) {
  const {workspace} = useLayouts();
  const [open, setOpen] = useState(false);
  const panels = usePanels();
  return (
    <div className="rail" style={{top, bottom}}>
      {WORKSPACES.filter(({key}) => key === workspace || panelsOf(key).some((panel) => panels.has(panel))).map(({key, title, icon}) => (
        <div key={key} className={key === workspace ? "rail-item on" : "rail-item"} onClick={() => openWorkspace(key)}>
          <Icon name={icon} size={17} color={key === workspace ? COLORS.white : COLORS.quiet} />
          <span>{title}</span>
        </div>
      ))}
      <div className="grow" />
      <div className="rail-item" onClick={() => setFinding(true)}>
        <Icon name="search" size={16} color={COLORS.quiet} />
        <span>Search</span>
      </div>
      <div className={open ? "rail-item open" : "rail-item"} onClick={() => setOpen(!open)}>
        <Icon name="assets" size={16} color={COLORS.quiet} />
        <span>Layout</span>
      </div>
      {open && <LayoutMenu onClose={() => setOpen(false)} />}
    </div>
  );
}
