import {HELD_FLAGS} from "./flagUses";
import {isSwitchOn} from "./gameFlags";
import {objectTitle} from "./names";
import OnOff from "./OnOff";
import Picker, {type Option} from "./Picker";
import type {ListedObject, Send} from "./protocol";
import Row from "./Row";
import {freeNumber, isNumbered, ITEMS, lifeOf, type Setting, sharedWith, unsetOf} from "./settings";
import {useLatest} from "./store";
import TextField from "./TextField";

const NOTHING = {
  item: "Nothing",
  switch: "None",
  path: "None",
  event: "None",
  taken: "None",
  number: "Not set",
  distance: "The usual",
};
const NOTHING_BITS = 3;
const MOST_LINKS = 4;

const itemOptions: Option[] = Object.entries(ITEMS)
  .sort(([a], [b]) => Number(a) - Number(b))
  .map(([key, title]) => ({key, title}));

interface FieldProps {
  setting: Setting;
  value: number;
  onChange: (value: number) => void;
}

interface Props extends FieldProps {
  object: ListedObject;
  objects: ListedObject[];
  send: Send;
}

function Choices({value, onChange, options}: Omit<FieldProps, "setting"> & {options: Option[]}) {
  const title = options.find(({key}) => key === String(value))?.title ?? `Number ${value}`;
  return <Picker value={title} chosen={String(value)} options={options} onPick={(key) => onChange(Number(key))} />;
}

function Value({setting, value, onChange}: FieldProps) {
  const unset = unsetOf(setting);
  const nothing = setting.bits > NOTHING_BITS ? NOTHING[setting.kind as keyof typeof NOTHING] : undefined;
  return (
    <div className="value">
      <TextField
        value={value === unset && nothing !== undefined ? nothing : String(value)}
        onCommit={(text) => {
          const typed = text.trim();
          if (/^\d+$/.test(typed)) onChange(Math.min(Number(typed), unset));
          else if (typed === "" && nothing !== undefined) onChange(unset);
        }}
      />
      {setting.kind === "distance" && value !== unset && <span className="quiet">meters</span>}
      {nothing !== undefined && value !== unset && (
        <button className="link" onClick={() => onChange(unset)}>
          Clear
        </button>
      )}
    </div>
  );
}

function LiveSwitch({value, room, send}: {value: number; room: number; send: Send}) {
  const {flags} = useLatest("flags");
  const on = flags && isSwitchOn(flags, value, room);
  if (on === null) return null;
  return (
    <div className="value">
      <span className="quiet">In the game now</span>
      <OnOff on={on} onChange={(next) => send({type: "setSwitch", number: value, room, on: next})} />
    </div>
  );
}

function Shared({setting, value, onChange, object, objects, send}: Props) {
  const linked = sharedWith(objects, object, setting, value);
  const more = linked.length - MOST_LINKS;
  const life = lifeOf(setting, value);
  const isOpen = setting.kind === "switch" ? value === unsetOf(setting) : linked.length > 0;
  const free = isOpen ? freeNumber(objects, setting) : null;
  const isSet = value !== unsetOf(setting) || setting.kind === "chest";
  return (
    <>
      {isSet && setting.kind === "switch" && object.room !== null && <LiveSwitch value={value} room={object.room} send={send} />}
      {isSet && life !== null && <span className="quiet">{life}</span>}
      {isSet &&
        linked.slice(0, MOST_LINKS).map((other) => (
          <div key={other.id} className="line clip" onClick={() => send({type: "select", id: other.id, frame: true})}>
            <span className="line-name">{`Shared with ${objectTitle(other)}`}</span>
          </div>
        ))}
      {isSet && more > 0 && <span className="quiet">{`and ${more} more`}</span>}
      {free !== null && (
        <button className="link" onClick={() => onChange(free)}>
          {`Use a free one (${free})`}
        </button>
      )}
    </>
  );
}

function PathLink({value, object, objects, send}: Omit<Props, "setting" | "onChange">) {
  const first = objects.find(({room, path}) => room === object.room && path?.path === value && path.point === 0);
  if (first === undefined) return null;
  return (
    <button
      className="link"
      onClick={() => {
        send({type: "paths", on: true});
        send({type: "select", id: first.id, frame: true});
      }}
    >
      {`Show the path (${first.path?.count} points)`}
    </button>
  );
}

export default function SettingField(props: Props) {
  const {setting} = props;
  const {label, kind, choices} = setting;
  const control = () => {
    switch (kind) {
      case "item":
        return <Choices {...props} options={[{key: String(unsetOf(setting)), title: NOTHING.item}, ...itemOptions]} />;
      case "choice":
        return <Choices {...props} options={choices.map(([key, title]) => ({key: String(key), title}))} />;
      case "story":
        return <Choices {...props} options={[{key: String(unsetOf(setting)), title: "None"}, ...HELD_FLAGS]} />;
      case "flag":
        return <Choices {...props} options={[{key: "0", title: "No"}, {key: "1", title: "Yes"}]} />;
      default:
        return <Value {...props} />;
    }
  };
  return (
    <Row label={label}>
      {control()}
      {isNumbered(setting) && <Shared {...props} />}
      {kind === "path" && <PathLink {...props} />}
    </Row>
  );
}
