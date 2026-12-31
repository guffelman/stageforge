import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import {movePanel, useLayouts} from "../state/layouts";
import {type Area, DRAWER, homeOf, WORKSPACES} from "../state/workspaces";
import {usePanels} from "./panels";

const OPENS: Record<Area, string> = {
  left: "menu-items",
  center: "menu-items",
  right: "menu-items leftward",
  bottom: "menu-items upward",
};

interface Props {
  area: Area;
  open: boolean;
  onOpen: (open: boolean) => void;
}

export default function AddPanel({area, open, onOpen}: Props) {
  const {workspace, layout} = useLayouts();
  const panels = usePanels();
  const used = [...Object.values(layout[workspace].areas).flat(), ...DRAWER];
  const free = [...panels.values()].filter(({key}) => !used.includes(key));
  return (
    <div className="add-panel">
      <button className="tool-button" onClick={() => onOpen(!open)}>
        <Icon name="add" size={11} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className={OPENS[area]} onClose={() => onOpen(false)}>
          {free.map(({key, title, icon}) => (
            <div
              key={key}
              className="menu-item"
              onClick={() => {
                onOpen(false);
                movePanel(key, area);
              }}
            >
              <Icon name={icon} size={13} color={COLORS.quiet} />
              <span className="menu-name">{title}</span>
              <div className="grow" />
              <span className="quiet">{WORKSPACES.find((each) => each.key === homeOf(key))?.title}</span>
            </div>
          ))}
        </Popover>
      )}
    </div>
  );
}
