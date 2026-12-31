const STAGE_GROUPS = [
  {key: "outdoors", title: "Outdoors", start: "F_"},
  {key: "dungeons", title: "Dungeons", start: "D_MN"},
  {key: "caves", title: "Caves", start: "D_SB"},
  {key: "interiors", title: "Interiors", start: "R_"},
  {key: "other", title: "Others", start: ""},
];

export interface StageGroup {
  key: string;
  title: string;
  stages: string[];
}

const groupOfStage = (stage: string) => STAGE_GROUPS.find(({start}) => stage.startsWith(start))?.key;

export function stageGroupsOf(stages: string[]): StageGroup[] {
  const groups = Map.groupBy(stages, groupOfStage);
  return STAGE_GROUPS.flatMap(({key, title}) => {
    const own = groups.get(key);
    return own === undefined ? [] : [{key, title, stages: own}];
  });
}
