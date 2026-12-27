import {Fragment, useState} from "react";

import ColorField from "../controls/ColorField";
import Icon from "../controls/Icon";
import OnOff from "../controls/OnOff";
import Picker from "../controls/Picker";
import Row from "../controls/Row";
import Slider from "../controls/Slider";
import type {ModelMaterial, Send, AlphaMode} from "../state/protocol";
import MaterialEffect from "./MaterialEffect";

const SURFACES: {key: AlphaMode; title: string; note: string}[] = [
  {key: "opaque", title: "Solid", note: "nothing shows through"},
  {key: "cutout", title: "With holes", note: "leaves, fences"},
  {key: "blend", title: "See-through", note: "glass, water"},
];

const OPAQUE = 255;
const alphaOf = (color: string) => parseInt(color.slice(7), 16);
const withAlpha = (color: string, alpha: number) =>
  color.slice(0, 7) + Math.round(alpha).toString(16).padStart(2, "0");

export default function MaterialRow({material, send}: {material: ModelMaterial; send: Send}) {
  const [open, setOpen] = useState(false);
  const {name, effect, alpha, doubleSided, colors, pictures, changed} = material;
  const setColor = (part: string, color: string) => send({type: "material", name, colors: {[part]: color}});
  const addEffect = (text: string) => {
    send({type: "material", name, hasEffect: true});
    send({type: "newEffect", material: name, text});
  };
  const surface = SURFACES.find(({key}) => key === alpha);

  return (
    <div className="well">
      <div className="line clip" onClick={() => setOpen(!open)}>
        <Icon name={open ? "closed" : "open"} size={9} />
        <span className="line-name">{name}</span>
        <div className="grow" />
        <span className={changed ? "edited" : "quiet"}>{changed ? "changed" : pictures[0]}</span>
      </div>
      {open && (
        <div className="section-body">
          <Row label="Surface">
            <Picker
              value={surface?.title ?? "The game's own mix"}
              chosen={alpha ?? undefined}
              options={SURFACES}
              onPick={(key) => {
                const picked = SURFACES.find((one) => one.key === key);
                if (picked !== undefined) send({type: "material", name, alpha: picked.key});
              }}
            />
          </Row>
          <Row label="Both sides">
            <OnOff on={doubleSided} onChange={(on) => send({type: "material", name, doubleSided: on})} />
          </Row>
          <MaterialEffect label="Effect" effect={effect} onAdd={addEffect} send={send} />
          {Object.entries(colors).map(([part, color]) => (
            <Fragment key={part}>
              <ColorField
                label={part}
                value={color.slice(0, 7)}
                onChange={(next) => setColor(part, withAlpha(next, alphaOf(color)))}
              />
              <Row label="Alpha">
                <Slider
                  share={alphaOf(color) / OPAQUE}
                  onChange={(share) => setColor(part, withAlpha(color, share * OPAQUE))}
                />
              </Row>
            </Fragment>
          ))}
          {changed && (
            <div className="actions">
              <button className="action" onClick={() => send({type: "restoreMaterial", name})}>Use original</button>
            </div>
          )}
        </div>
      )}
    </div>
  );
}
