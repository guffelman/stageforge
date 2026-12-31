export type GameKind = "chest";

export type MissionGoal = "told" | "item" | "rupees" | "beat" | "stage" | "switch" | "story";

export interface StageBit {
  kind: "chest" | "taken" | "switch";
  number: number;
  on: boolean;
}
