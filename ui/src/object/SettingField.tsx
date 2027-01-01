import Icon, {COLORS} from "../controls/Icon";
import OnOff from "../controls/OnOff";
import Picker, {type Option} from "../controls/Picker";
import Row from "../controls/Row";
import Slider from "../controls/Slider";
import TextField from "../controls/TextField";
import {Tip, useTip} from "../controls/Tip";
import {freeNumber, HELD_FLAGS, isNumbered, isSet, isSwitchOn, lifeOf, objectTitle, readLive, Says, SceneStart, type Setting, sharedWith, unsetOf, useEffectOptions, useItems, writeLive} from "../courage";
import type {ListedObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {usePlaceWord} from "../stage/placeWord";

const NOTHING = {
  item: "Nothing",
  switch: "None",
  path: "None",
  event: "None",
  taken: "None",
  number: "Not set",
  camera: "Not set",
  distance: "The usual",
};
const NOTHING_BITS = 3;
const MOST_LINKS = 4;
const USUAL_SIZE = 10;
const MOST_SIZE = 50;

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

function distinct(choices: Setting["choices"], value: number) {
  const now = choices.find(([key]) => key === value);
  return choices.filter(([key, title], at) => (title === now?.[1] ? key === value : choices.findIndex((other) => other[1] === title) === at));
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

function Size({setting, value, onChange}: FieldProps) {
  const size = value === unsetOf(setting) ? USUAL_SIZE : value;
  return (
    <div className="value">
      <Slider share={size / MOST_SIZE} onChange={(share) => onChange(Math.max(1, Math.round(share * MOST_SIZE)))} />
      <span className="amount">{`${size / USUAL_SIZE} x`}</span>
    </div>
  );
}

function EffectChoice(props: FieldProps) {
  return <Choices {...props} options={useEffectOptions()} />;
}

function CameraChoice(props: FieldProps) {
  const {cameras} = useLatest("cameras");
  if (cameras.length === 0) return <Value {...props} />;
  return <Choices {...props} options={cameras.map(({title, use}, at) => ({key: String(at), title, note: use}))} />;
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
  const hasNumber = isSet(setting, value);
  return (
    <>
      {hasNumber && setting.kind === "switch" && object.room !== null && <LiveSwitch value={value} room={object.room} send={send} />}
      {hasNumber && life !== null && <span className="quiet">{life}</span>}
      {hasNumber &&
        linked.slice(0, MOST_LINKS).map((other) => (
          <div key={other.id} className="line clip" onClick={() => send({type: "select", id: other.id, frame: true})}>
            <span className="line-name">{`Shared with ${objectTitle(other)}`}</span>
          </div>
        ))}
      {hasNumber && more > 0 && <span className="quiet">{`and ${more} more`}</span>}
      {free !== null && (
        <button className="link" onClick={() => onChange(free)}>
          {`Use a free one (${free})`}
        </button>
      )}
    </>
  );
}

function Item({setting, value, onChange, object, send}: Props) {
  const {fields} = useLatest("fields");
  const {tip, tipProps} = useTip();
  const options = [{key: String(unsetOf(setting)), title: NOTHING.item}, ...useItems()];
  const inStage = options.find(({key}) => key === String(value))?.title ?? `Number ${value}`;
  const live = readLive(setting, object.name, fields) ?? value;
  const {one} = usePlaceWord();
  const change = (next: number) => {
    const command = writeLive(setting, object.name, fields, next);
    if (command !== null) send(command);
    if (next !== value) onChange(next);
  };
  return (
    <div className="modded">
      <Choices value={live} onChange={change} options={options} />
      {live !== value && (
        <div className="info" {...tipProps(`Changed by a mod. The ${one} has ${inStage}`)}>
          <Icon name="info" size={15} color={COLORS.text} />
        </div>
      )}
      <Tip tip={tip} />
    </div>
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
        return <Item {...props} />;
      case "choice":
        return <Choices {...props} options={distinct(choices, props.value).map(([key, title]) => ({key: String(key), title}))} />;
      case "story":
        return <Choices {...props} options={[{key: String(unsetOf(setting)), title: "None"}, ...HELD_FLAGS]} />;
      case "effect":
        return <EffectChoice {...props} />;
      case "camera":
        return <CameraChoice {...props} />;
      case "size":
        return <Size {...props} />;
      case "talk":
        return <Says value={props.value} onChange={props.onChange} send={props.send} />;
      case "event":
        return (
          <>
            <SceneStart value={props.value} unset={unsetOf(setting)} onChange={props.onChange} />
            <Value {...props} />
          </>
        );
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
