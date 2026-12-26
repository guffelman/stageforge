import Dialog from "../controls/Dialog";
import {COLORS} from "../controls/Icon";
import IconTile from "../controls/IconTile";
import type {Send} from "../state/protocol";
import {closeRecent, useLatest} from "../state/store";

export default function RecentProjects({send}: {send: Send}) {
  const {projects, first} = useLatest("recent");
  if (projects === null) return null;
  const open = (path: string) => {
    if (!first) closeRecent();
    send({type: "openProject", path});
  };
  return (
    <Dialog
      icon="project"
      color={COLORS.chest}
      title={first ? "Which project do you want to work on?" : "Recent projects"}
      note={projects.length === 0 ? "Projects you open or save show up here" : "Pick one, or start a new one"}
      actions={[
        {title: "New project", onPick: () => send({type: "newProject"})},
        {title: "Open project", onPick: () => send({type: "chooseProject"})},
      ]}
      onClose={first ? undefined : closeRecent}
      wide
    >
      {projects.length > 0 && (
        <div className="recent">
          {projects.map(({name, path, there}) => (
            <div key={path} className={there ? "recent-item" : "recent-item gone"} onClick={() => there && open(path)}>
              <IconTile icon="folder" color={there ? COLORS.chest : COLORS.faint} />
              <div className="subject-about">
                <span className="strong line-name">{name}</span>
                <span className="quiet line-name">{path}</span>
              </div>
              {!there && <span className="missing">Not there any more</span>}
            </div>
          ))}
        </div>
      )}
    </Dialog>
  );
}
