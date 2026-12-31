import Icon, {COLORS} from "../controls/Icon";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import {archiveTitle, fileStem, isPictureFile} from "../courage";
import type {ModelDetails, ModelPicture, Send} from "../state/protocol";
import MaterialRow from "./MaterialRow";

const fileName = (path: string) => path.split("/").pop() ?? path;

function PictureRow({picture, send}: {picture: ModelPicture; send: Send}) {
  const {name, width, height, preview, source} = picture;
  return (
    <div className="picture-row">
      {preview === null ? <div className="picture-preview" /> : <img className="picture-preview" src={preview} />}
      <div className="picture-about">
        <span className="line-name">{name}</span>
        <span className="quiet">
          {preview === null ? "Filled in by the game" : `${width} x ${height}${source === null ? "" : ", changed"}`}
        </span>
        {preview !== null && (
          <div className="actions">
            <button className="action small" onClick={() => send({type: "editPicture", name})}>Edit</button>
            <button className="action small" onClick={() => send({type: "loadPicture", name})}>Replace</button>
            {source !== null && (
              <button className="action small" onClick={() => send({type: "restorePicture", name})}>Undo</button>
            )}
          </div>
        )}
      </div>
    </div>
  );
}

export default function ModelPanel({model, send}: {model: ModelDetails; send: Send}) {
  const {archive, file, triangles, joints, source, painted, pictures, materials} = model;
  const isPicture = isPictureFile(file);
  const changed = source !== "" || painted || pictures.some((one) => one.source !== null) || materials.some((one) => one.changed);
  return (
    <div className="inspector">
      <Subject
        icon={isPicture ? "picture" : "actor"}
        color={isPicture ? COLORS.water : COLORS.actor}
        title={fileStem(file)}
        note={archiveTitle(archive)}
      >
        <button className="action" onClick={() => send({type: "closeModel"})}>
          <Icon name="back" size={11} />
          <span>Close</span>
        </button>
      </Subject>
      {!isPicture && (
        <Section title="Shape">
          <span className="quiet">
            {`${triangles.toLocaleString()} triangles, ${joints} ${joints === 1 ? "bone" : "bones"}`}
          </span>
          {source !== "" && <span className="edited">{fileName(source)}</span>}
          <div className="actions">
            <button className="action primary" onClick={() => send({type: "editModel"})}>
              <Icon name="edit" color={COLORS.white} />
              <span>Edit in Blender</span>
            </button>
            <button className="action" onClick={() => send({type: "loadModel"})}>Load file</button>
            {changed && (
              <button className="action" onClick={() => send({type: "restoreModel"})}>Use original</button>
            )}
          </div>
        </Section>
      )}
      {!isPicture && (
        <Section title="Paint">
          <span className="quiet">
            {painted ? "This model is painted" : "Color the model, or make parts of it see-through, with a brush"}
          </span>
          <div className="actions">
            <button className="action" onClick={() => send({type: "mode", mode: "paint"})}>Paint</button>
            {painted && (
              <button className="action" onClick={() => send({type: "clearPaint"})}>Take the paint off</button>
            )}
          </div>
        </Section>
      )}
      <Section title="Pictures" count={pictures.length}>
        {pictures.map((picture, index) => (
          <PictureRow key={`${index} ${picture.name}`} picture={picture} send={send} />
        ))}
      </Section>
      {materials.length > 0 && (
        <Section title="Materials" count={materials.length}>
          {materials.map((material, index) => (
            <MaterialRow key={`${index} ${material.name}`} material={material} send={send} />
          ))}
        </Section>
      )}
    </div>
  );
}
