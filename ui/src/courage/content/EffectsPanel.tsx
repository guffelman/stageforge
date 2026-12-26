import ColorField from "../../controls/ColorField";
import Empty from "../../controls/Empty";
import Icon from "../../controls/Icon";
import ListPicker from "../../controls/ListPicker";
import PageList from "../../controls/PageList";
import type {PanelProps} from "../../controls/panel";
import Row from "../../controls/Row";
import Slider from "../../controls/Slider";
import TextField from "../../controls/TextField";
import type {OwnEffect, Send} from "../../state/protocol";
import {useGoTo, useLatest, usePlace} from "../../state/store";
import {EFFECT_OPTIONS, effectPlace, EFFECTS_TAB, newEffect} from "../effects";
import {GROUPS} from "../groups";

const HEAD = 36;
const MOST_SHARE = 10;
const FIRST_COLOR = "#5fb4e0";
const NO_PICTURE = {key: "", title: "The one it has"};
const {icon, color: iconColor} = GROUPS.weather;

type Share = "size" | "amount" | "speed" | "life" | "area";

const SHARES: [Share, string][] = [
  ["size", "Size"],
  ["amount", "Amount"],
  ["speed", "Speed"],
  ["life", "Lasts"],
  ["area", "Spread"],
];

const toSlider = (share: number) => (Math.log10(share) / Math.log10(MOST_SHARE) + 1) / 2;
const fromSlider = (place: number) => Number((MOST_SHARE ** (place * 2 - 1)).toFixed(2));

interface EditorProps {
  effect: OwnEffect;
  height: number;
  onChange: (part: Partial<OwnEffect>) => void;
  onRemove: () => void;
  send: Send;
}

function ColorRows({color, onChange}: {color: string; onChange: (color: string) => void}) {
  if (color === "") {
    return (
      <Row label="Color">
        <button className="link" onClick={() => onChange(FIRST_COLOR)}>Choose a color</button>
      </Row>
    );
  }
  return (
    <>
      <ColorField label="Color" value={color} onChange={onChange} />
      <Row label="">
        <button className="link" onClick={() => onChange("")}>Back to its own colors</button>
      </Row>
    </>
  );
}

function ShareRow({title, share, onChange}: {title: string; share: number; onChange: (share: number) => void}) {
  return (
    <Row label={title}>
      <div className="value">
        <Slider share={toSlider(share)} onChange={(place) => onChange(fromSlider(place))} />
        <span className="amount">{`${share} x`}</span>
        {share !== 1 && <button className="link" onClick={() => onChange(1)}>Reset</button>}
      </div>
    </Row>
  );
}

function Editor({effect, height, onChange, onRemove, send}: EditorProps) {
  const {assets} = useLatest("files");
  const {number, name, from, color, picture} = effect;
  const pictures = assets.filter(({kind}) => kind === "picture").map(({path}) => ({key: path, title: path}));
  return (
    <div className="column grow">
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={name} onCommit={(next) => next.trim() !== "" && onChange({name: next.trim()})} />
        </div>
        <button className="action" onClick={() => send({type: "addEffect", number})}>
          <Icon name="add" size={12} />
          <span>Place in the scene</span>
        </button>
        <div className="grow" />
        <button className="action" onClick={onRemove}>Remove</button>
      </div>
      <div className="item-page" style={{height: height - HEAD}}>
        <div className="item-fields">
          <Row label="Made from">
            <ListPicker options={EFFECT_OPTIONS} value={String(from)} empty="Missing effect" onPick={(key) => onChange({from: Number(key)})} />
          </Row>
          <ColorRows color={color} onChange={(next) => onChange({color: next})} />
          <Row label="Picture">
            <ListPicker options={[NO_PICTURE, ...pictures]} value={picture} empty="Missing file" onPick={(key) => onChange({picture: key})} />
          </Row>
        </div>
        <div className="item-fields">
          {SHARES.map(([key, title]) => (
            <ShareRow key={key} title={title} share={effect[key]} onChange={(share) => onChange({[key]: share})} />
          ))}
        </div>
      </div>
    </div>
  );
}

export default function EffectsPanel({height, send}: PanelProps) {
  const {effects} = useLatest("effects");
  const place = usePlace("effects");
  const goTo = useGoTo();
  const at = Math.max(0, effects.findIndex(({number}) => effectPlace(number) === place));
  const shown = effects[at];
  const change = (next: OwnEffect[]) => send({type: "editEffects", effects: next});
  const create = (name: string) => {
    const effect = newEffect(effects, name);
    if (effect === null) return;
    change([...effects, effect]);
    goTo(effectPlace(effect.number));
  };
  return (
    <div className="settings" style={{height}}>
      <PageList
        pages={effects}
        shown={shown?.number}
        placeOf={effectPlace}
        icon={icon}
        color={iconColor}
        title="New effect"
        onCreate={create}
      />
      {shown === undefined ? (
        <Empty icon={icon} text="Make effects of your own from one of the game, with another color, size or picture" height={height} />
      ) : (
        <Editor
          key={shown.number}
          effect={shown}
          send={send}
          height={height}
          onChange={(part) => change(effects.with(at, {...shown, ...part}))}
          onRemove={() => {
            change(effects.toSpliced(at, 1));
            goTo(EFFECTS_TAB);
          }}
        />
      )}
    </div>
  );
}
