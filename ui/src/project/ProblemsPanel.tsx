import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import type {Problem} from "../courage";
import {useGoTo} from "../state/store";
import {useProblems} from "./useProblems";
import {usePlaceWord} from "../stage/placeWord";

export const PROBLEMS = "problems";

export default function ProblemsPanel({height, send}: PanelProps) {
  const problems = useProblems();
  const goTo = useGoTo();
  const {one} = usePlaceWord();
  const show = ({place, object, script}: Problem) => {
    if (script !== undefined) send({type: "openScript", ...script});
    if (object !== undefined) send({type: "select", id: object, frame: true});
    if (place !== undefined) goTo(place);
  };
  if (problems.length === 0) {
    return <Empty icon="check" text={`No problems found in this project and the open ${one}`} height={height} />;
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
