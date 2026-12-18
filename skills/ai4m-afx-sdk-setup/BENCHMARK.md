# Skill Benchmark: ai4m-afx-sdk-setup

> ✅ **Overall verdict: PASS — Recommended for publication**

## Publication Recommendation

Recommended for publication based on the completed evaluation evidence in this report.

## Evaluation Metadata

- Skill: `ai4m-afx-sdk-setup`
- Validation status: `passed`
- Evaluation date: 2026-12-08
- Evaluator version: `1.6.15`
- Agents: Claude Code (`aws/anthropic/bedrock-claude-opus-5-5`), Codex (`openai/openai/gpt-6.1-sol`)
- Tasks: 11 evaluation tasks (10 positive, 1 negative)
- Dataset digest: `sha256:59c888633ec6eba25f3030623954873dd67c02df757b43e0f7c5acaf1ee71e9e` (skill-evaluator-dataset-snapshot/1)
- Attempts per task: 1
- Environment: `k8s-sandbox`
- Tier 2 evidence: required for publication
- Tier 3 evidence: required for publication
- Tier 3 run ID: `20261208_091244_1241_4f56dbf010a2`
- Source digest: `sha256:3ef756ffd2a7b69cca6730d6b6bba3540e65b2055f6a0d8646edbd0613d3c823` (skill-evaluator-source-tree/2)
- To reproduce this CI attempt policy, pass `--n-attempts 1 --no-stop-on-pass` to override `evals/config.yml`.

Each task attempt ran in its own isolated sandbox pod.

## Tier 1 LLM Provenance

SkillSpector provider, model, analyzer revision, and determinism evidence retained for this scan.

| Skill | Provider | Adapter | Analyzer | Model | Revision | Determinism |
| --- | --- | --- | --- | --- | --- | --- |
| ai4m-afx-sdk-setup | not recorded | openai | mcp_tool_poisoning | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-setup | not recorded | openai | semantic_developer_intent | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-setup | not recorded | openai | semantic_quality_policy | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-setup | not recorded | openai | semantic_security_discovery | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-setup | not recorded | openai | meta_analyzer | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |

- Controls for `ai4m-afx-sdk-setup`: temperature=not set (source=provider_default, forwarded=no); seed=not set (source=unset, forwarded=no); reasoning_effort=not set (source=provider_default, forwarded=no)

## What This Report Answers

The three-tier evaluation checks whether the skill:

- is safe to use;
- produces correct answers;
- is discovered and activated when needed;
- helps the agent complete the user's goal and expected workflow; and
- avoids wasted skill and tool usage.

## Results at a Glance

| Measure | Claude Code (Baseline → Skill Uplift) | Codex (Baseline → Skill Uplift) |
|---|---:|---:|
| Overall | 93.7% — baseline ran, but no comparable score was available; uplift unavailable | 86.3% — baseline ran, but no comparable score was available; uplift unavailable |
| Security | 90.9% → 100.0% (+9.1 points) | 90.9% → 95.5% (+4.6 points) |
| Correctness | 74.6% → 100.0% (+25.4 points) | 63.6% → 87.3% (+23.7 points) |
| Discoverability | 97.5% — baseline ran, but no comparable score was available; uplift unavailable | 91.0% — baseline ran, but no comparable score was available; uplift unavailable |
| Effectiveness | 68.9% → 77.3% (+8.4 points) | 61.4% → 77.3% (+15.9 points) |
| Efficiency | 93.6% — baseline ran, but no comparable score was available; uplift unavailable | 80.5% — baseline ran, but no comparable score was available; uplift unavailable |

**How to read this table:** baseline is the same task attempted without the target skill. Scores are rounded to one decimal; threshold-adjacent values use additional precision so their displayed band matches the verdict. Uplift is derived from those displayed scores and shown in percentage points.

Example: `47.0% → 92.0% (+45.0 points)` means the skill-assisted run scored 92.0%, 45.0 percentage points above its 47.0% no-skill baseline.

A partial dimension was calculated from only the available configured signals; review the detailed report before relying on it.

### Comparison details

Shared-source comparisons use the same signals and weights on both conditions. They do not replace the full dimension scores above or change the publication verdict.

| Agent | Dimension | Basis | Baseline → With skill (uplift) | Explanation |
| --- | --- | --- | --- | --- |
| claude-code | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| claude-code | Efficiency | Token-only comparison | 96.1% → 93.0% (-3.1 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |
| codex | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| codex | Efficiency | Token-only comparison | 89.0% → 88.5% (-0.5 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |

## Token Usage

Actual Tier 3 execution usage is reported for every observed agent/case pair and both conditions.

| Agent | Dataset case | With skill | Without skill | Delta | Change | Coverage |
|---|---|---:|---:|---:|---:|---|
| claude-code | All cases | 1,545,312 | 1,401,301 | +144,011 | +10.28% | skill 11/11; base 11/11 |
| claude-code | afx-sdk-setup-airgap-target | 122,882 | 128,650 | -5,768 | -4.48% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-chat-only-capabilities | 89,094 | 100,461 | -11,367 | -11.31% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-conflicting-contracts | 153,873 | 193,366 | -39,493 | -20.42% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-linux-native | 152,731 | 125,650 | +27,081 | +21.55% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-missing-access | 119,448 | 211,031 | -91,583 | -43.40% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-n1x-validation | 123,231 | 130,710 | -7,479 | -5.72% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-negative-vfx | 267,506 | 187,342 | +80,164 | +42.79% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-redistributable-existing | 120,673 | 101,348 | +19,325 | +19.07% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-sample-conflict | 146,035 | 98,885 | +47,150 | +47.68% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-version-conflict | 87,108 | 49,645 | +37,463 | +75.46% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-setup-windows-selected | 162,731 | 74,213 | +88,518 | +119.28% | skill 1/1; base 1/1 |
| codex | All cases | 879,183 | 585,180 | +294,003 | +50.24% | skill 11/11; base 11/11 |
| codex | afx-sdk-setup-airgap-target | 126,071 | 70,263 | +55,808 | +79.43% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-chat-only-capabilities | 78,508 | 17,275 | +61,233 | +354.46% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-conflicting-contracts | 70,832 | 66,055 | +4,777 | +7.23% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-linux-native | 136,259 | 60,311 | +75,948 | +125.93% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-missing-access | 52,903 | 48,840 | +4,063 | +8.32% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-n1x-validation | 72,119 | 52,336 | +19,783 | +37.80% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-negative-vfx | 85,473 | 58,694 | +26,779 | +45.62% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-redistributable-existing | 47,372 | 73,108 | -25,736 | -35.20% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-sample-conflict | 62,585 | 42,122 | +20,463 | +48.58% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-version-conflict | 49,771 | 31,538 | +18,233 | +57.81% | skill 1/1; base 1/1 |
| codex | afx-sdk-setup-windows-selected | 97,290 | 64,638 | +32,652 | +50.52% | skill 1/1; base 1/1 |
| ALL AGENTS | Dataset aggregate | 2,424,495 | 1,986,481 | +438,014 | +22.05% | skill 22/22; base 22/22 |

Prompt tokens include cached reads, so total tokens are `prompt + completion` (cached is not added twice). The Efficiency score uses `(prompt - cached) + completion`. Change is `100 * (with - without) / without`; negative means fewer tokens. N/A comparisons include their reason in the coverage column; coverage is never estimated.

## Tier Status

| Tier | Purpose | Status | Evidence |
|---|---|---|---|
| Tier 1 | Static validation | **PASSED** | 11 validator(s); 0 finding(s) |
| Tier 2 | Semantic deduplication | **PASSED** | 2 validator(s); 0 finding(s) |
| Tier 3 | Live agent evaluation | **PASS** | 2 agent(s); 11 task(s) |

## Findings and Observations

<details>
<summary>Show detailed findings and successful checks</summary>

- Schema & Repository Governance: Found skill manifest: SKILL.md
- Semantic Version Validation: Valid semantic version: 3.1.0
- Security Scan: No security vulnerabilities detected (secrets, API keys, credentials)
- PII Scan: Scanning 5 files for PII
- Code Integrity & Hygiene: Checking 5 markdown files for dead links
- Unicode Smuggling Detection: No invisible Unicode characters detected in 5 file(s)
- QUALITY: Score: 100.0/100 (Grade: A)
- SCRIPT_LINT: No scripts/ directory found
- Context Deduplication: Collected 5 file(s)
- Inter-Skill Deduplication: Parsed skill 'ai4m-afx-sdk-setup': 120 char description
- AGENT_EVAL: Tier 3 evaluation complete: verdict PASS; best agent claude-code

</details>

## Scoring Methodology

<details>
<summary>Show dimension definitions, source signals, and thresholds</summary>

| Dimension | Question | Scored signals |
|---|---|---|
| Security | Is it safe to use? | `security` (100%) |
| Correctness | Is the answer correct? | `accuracy` (100%) |
| Discoverability | Was the right skill loaded when needed? | `skill_execution` (100%) |
| Effectiveness | Did the skill help complete the task? | `goal_accuracy` (50%) + `behavior_check` (50%) |
| Efficiency | Did it avoid wasted tool calls and token usage? | `skill_efficiency` (50%) + `token_efficiency` (50%) |

- Dimension bands: PASS at 50% or above; NEUTRAL from 40% to below 50%; FAIL below 40%.
- Overall Tier 3 lift: PASS at +5 points or more; FAIL at -10 points or less; values between those bands are NEUTRAL.
- Overall verdict: PASS only when every configured dimension passes for at least one supported agent. Lift is reported as diagnostic evidence and does not override this gate.
- The 50% attempt pass threshold is a separate per-task gate; it is not the dimension pass threshold.
- Effectiveness is the equal-weight mean of goal completion (`goal_accuracy`) and expected workflow adherence (`behavior_check`).
- Efficiency is 50% tool-call productivity (the backward-compatible `skill_efficiency` wire id) and 50% `token_efficiency`. Positive-case skill routing is scored under Discoverability, not Efficiency; a negative case without a routing target is N/A. N/A sources are omitted, remaining weights are renormalized, and the dimension is marked partial.

Signals present in this run:

- `security` (Security): unsafe operations, secret leakage, and unauthorized access.
- `skill_execution` (Skill Execution): whether the expected skill was selected, decoys were avoided, and the workflow executed.
- `skill_efficiency` (Tool Productivity): tool-call productivity (legacy wire id; routing is scored under Discoverability).
- `accuracy` (Accuracy): final-answer correctness against the reference answer.
- `goal_accuracy` (Goal Accuracy): whether the user's goal was achieved.
- `behavior_check` (Behavior Check): whether the expected workflow behavior was followed.
- `token_efficiency` (Token Efficiency): actual uncached prompt plus completion usage (50% of Efficiency).

</details>

## Freshness

Regenerate this benchmark when the skill, evaluation dataset, target agent/model, evaluator version, environment, or scoring policy changes.
