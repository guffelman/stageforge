import type {Play, Send} from "./protocol";
import Section from "./Section";

export default function PlaySection({play, send}: {play: Play; send: Send}) {
  const {framework, frameworks, program, problems} = play;
  const title = frameworks.find(({id}) => id === framework)?.title ?? framework;
  return (
    <Section title="Play">
      {frameworks.length > 1 && (
        <div className="actions">
          {frameworks.map(({id, title: name}) => (
            <button
              key={id}
              className={id === framework ? "action primary" : "action"}
              onClick={() => send({type: "framework", id})}
            >
              {name}
            </button>
          ))}
        </div>
      )}
      <span className="quiet">{`Starts ${title} on the ground below the camera, with its own saves and mods`}</span>
      <span className="quiet path">{program === "" ? `${title} was not found yet` : program}</span>
      <div className="actions">
        <button className="action" onClick={() => send({type: "chooseGame"})}>
          {`Choose ${title}`}
        </button>
      </div>
      {problems.map((problem) => (
        <span key={problem} className="problem">
          {problem}
        </span>
      ))}
    </Section>
  );
}
