import Empty from "../../controls/Empty";
import Icon, {COLORS} from "../../controls/Icon";
import ListPicker from "../../controls/ListPicker";
import NameButton from "../../controls/NameButton";
import PageList from "../../controls/PageList";
import type {PanelProps} from "../../controls/panel";
import Row from "../../controls/Row";
import TextField from "../../controls/TextField";
import type {ModItem, Send} from "../../state/protocol";
import {useGoTo, useLatest, usePlace} from "../../state/store";
import {USES} from "../names";
import ActionRows from "../story/ActionRows";
import TalkText from "../story/TalkText";
import {DRAWN, isOwnUse, ITEMS_TAB, itemPlace, lookChange, lookOptions, newItem, newUseName, useNote, useOptions} from "./modItems";

const HEAD = 36;

interface EditorProps {
  item: ModItem;
  height: number;
  onChange: (part: Partial<ModItem>) => void;
  onRemove: () => void;
  send: Send;
}

function UseRows({item, onChange, send}: Pick<EditorProps, "item" | "onChange" | "send">) {
  const {scripts} = useLatest("files");
  const {use, used} = item;
  const isOwn = isOwnUse(scripts, use);
  const create = (title: string) => {
    const name = newUseName(scripts, title);
    send({type: "newUse", name, from: use || "eat"});
    onChange({use: name});
  };
  return (
    <>
      <Row label="On a button">
        <ListPicker options={useOptions(scripts)} value={use} empty="Missing script" onPick={(name) => onChange({use: name})} />
      </Row>
      <div className="actions">
        {isOwn && (
          <button className="action" onClick={() => send({type: "openScript", stage: USES, name: use})}>
            <Icon name="edit" size={12} />
            <span>Edit script</span>
          </button>
        )}
        <NameButton icon="add" title="Make a new action" hint="Name, such as juggle" onName={create} />
        <span className="quiet">{useNote(use)}</span>
      </div>
      {use !== "" && (
        <ActionRows label="Using it" nothing="Nothing more" action={used.action} value={used.value} onChange={(next) => onChange({used: next})} />
      )}
    </>
  );
}

function Editor({item, height, onChange, onRemove, send}: EditorProps) {
  const {assets} = useLatest("files");
  const look = (part: "model" | "picture") => (
    <ListPicker
      options={part === "picture" && typeof item.model === "string" ? [DRAWN, ...lookOptions(assets, part)] : lookOptions(assets, part)}
      value={String(item[part])}
      empty="Missing file"
      onPick={(key) => onChange(lookChange(item, part, key))}
    />
  );
  return (
    <div className="column grow">
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={item.name} onCommit={(name) => name.trim() !== "" && onChange({name: name.trim()})} />
        </div>
        <span className="quiet">Pick it in a chest, an item on the ground, a conversation or a menu button</span>
        <div className="grow" />
        <button className="action" onClick={onRemove}>Remove</button>
      </div>
      <div className="item-page" style={{height: height - HEAD}}>
        <div className="item-fields">
          <Row label="When found">
            <TalkText text={item.found} onCommit={(found) => onChange({found})} />
          </Row>
          <Row label="Explains">
            <TalkText text={item.text} onCommit={(text) => onChange({text})} />
          </Row>
          <Row label="Looks like">{look("model")}</Row>
          <Row label="Picture">{look("picture")}</Row>
          <ActionRows label="Finding it" nothing="Nothing more" action={item.action} value={item.value} onChange={onChange} />
          <Row label="In scripts">
            <TextField value={item.key} onCommit={(key) => onChange({key: key.trim()})} />
          </Row>
        </div>
        <div className="item-fields">
          <UseRows item={item} onChange={onChange} send={send} />
        </div>
      </div>
    </div>
  );
}

export default function ItemsPanel({height, send}: PanelProps) {
  const {items} = useLatest("items");
  const place = usePlace("items");
  const goTo = useGoTo();
  const at = Math.max(0, items.findIndex(({number}) => itemPlace(number) === place));
  const shown = items[at];
  const change = (next: ModItem[]) => send({type: "editItems", items: next});
  const create = (name: string) => {
    const item = newItem(items, name);
    if (item === null) return;
    change([...items, item]);
    goTo(itemPlace(item.number));
  };
  return (
    <div className="settings" style={{height}}>
      <PageList
        pages={items}
        shown={shown?.number}
        placeOf={itemPlace}
        icon="item"
        color={COLORS.chest}
        title="New item"
        onCreate={create}
      />
      {shown === undefined ? (
        <Empty icon="item" text="Make items of your own, with their own name, text and effect" height={height} />
      ) : (
        <Editor
          key={shown.number}
          item={shown}
          send={send}
          height={height}
          onChange={(part) => change(items.with(at, {...shown, ...part}))}
          onRemove={() => {
            change(items.toSpliced(at, 1));
            goTo(ITEMS_TAB);
          }}
        />
      )}
    </div>
  );
}
