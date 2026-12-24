import Icon, {COLORS} from "./Icon";
import {archiveTitle, fileStem} from "./names";
import type {GameFile, Send} from "./protocol";
import Section from "./Section";

export default function ModelFiles({files, send}: {files: GameFile[]; send: Send}) {
  return (
    <Section title="Model">
      <div className="well">
        {files.map(({archive, file}) => (
          <div key={`${archive}/${file}`} className="line clip" onClick={() => send({type: "openModel", archive, file})}>
            <Icon name="actor" size={12} color={COLORS.actor} />
            <span className="line-name">{fileStem(file)}</span>
            <div className="grow" />
            <span className="quiet">{archiveTitle(archive)}</span>
            <Icon name="edit" size={11} color={COLORS.quiet} />
          </div>
        ))}
      </div>
    </Section>
  );
}
