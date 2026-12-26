import Empty from "./Empty";
import type {Problem} from "./findProblems";
import Icon, {COLORS} from "./Icon";
import List from "./List";
import type {PanelProps} from "./panel";
import {useGoTo} from "./store";
import {useProblems} from "./useProblems";

export const PROBLEMS = "problems";

export default function ProblemsPanel({height, send}: PanelProps) {
  const problems = useProblems();
  const goTo = useGoTo();
  const show = ({place, object}: Problem) => {
    if (object !== undefined) send({type: "select", id: object, frame: true});
    if (place !== undefined) goTo(place);
  };
  if (problems.length === 0) {
    return <Empty icon="check" text="No problems found in this project and the open stage" height={height} />;
  }
  return (
    <List items={problems} height={height} keyOf={({title, text, object = 0}) => `${title} ${text} ${object}`}>
      {(problem) => (
        <div className="line problem-line" onClick={() => show(problem)}>
          <Icon name="warning" size={12} color={COLORS.chest} />
          <span className="strong">{problem.title}</span>
          <span className="line-name">{problem.text}</span>
        </div>
      )}
    </List>
  );
}
