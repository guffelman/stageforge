import Empty from "../../controls/Empty";
import type {PanelProps} from "../../controls/panel";
import TextField from "../../controls/TextField";
import type {ModMenu} from "../../state/protocol";
import {useLatest} from "../../state/store";
import MenuPieces, {AddPiece} from "./MenuPieces";
import MenuPreview from "./MenuPreview";

const HEAD = 36;

export default function MenuPanel({height, send}: PanelProps) {
  const {menu} = useLatest("menu");
  const {name} = useLatest("project");
  const title = menu.title || name;
  const change = (part: Partial<ModMenu>) => send({type: "editMenu", menu: {...menu, title, ...part}});
  return (
    <div className="column" style={{height}}>
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={title} onCommit={(next) => change({title: next.trim()})} />
        </div>
        <AddPiece pieces={menu.pieces} onChange={(pieces) => change({pieces})} />
        <div className="grow" />
        <span className="quiet">Players open it in the game under Mods</span>
      </div>
      <div className="menu-body" style={{height: height - HEAD}}>
        <div className="talk-page menu-pieces">
          {menu.pieces.length === 0 ? (
            <Empty icon="switch" text="Add switches, choices and buttons for the players of your mod" height={height - 2 * HEAD} />
          ) : (
            <MenuPieces pieces={menu.pieces} onChange={(pieces) => change({pieces})} />
          )}
        </div>
        <div className="talk-page menu-preview">
          <MenuPreview title={title} pieces={menu.pieces} />
        </div>
      </div>
    </div>
  );
}
