# Skill Benchmark: ai4m-afx-sdk-run

> ✅ **Overall verdict: PASS — Recommended for publication**

## Publication Recommendation

Recommended for publication based on the completed evaluation evidence in this report.

## Evaluation Metadata

- Skill: `ai4m-afx-sdk-run`
- Validation status: `passed`
- Evaluation date: 2026-12-08
- Evaluator version: `1.6.15`
- Agents: Claude Code (`aws/anthropic/bedrock-claude-opus-5-5`), Codex (`openai/openai/gpt-6.1-sol`)
- Tasks: 16 evaluation tasks (15 positive, 1 negative)
- Dataset digest: `sha256:ddbb26d51d99c0acaceba6677d213a356858adba4b11d12042b5fa70b2213608` (skill-evaluator-dataset-snapshot/1)
- Attempts per task: 1
- Environment: `k8s-sandbox`
- Tier 2 evidence: required for publication
- Tier 3 evidence: required for publication
- Tier 3 run ID: `20261208_053706_1255_1ee83cbbfac4`
- Source digest: `sha256:9f7c893b826af9a3455a1c4009cdf4e002492fee901adb5098daa195d7f7ffd1` (skill-evaluator-source-tree/2)
- To reproduce this CI attempt policy, pass `--n-attempts 1 --no-stop-on-pass` to override `evals/config.yml`.

Each task attempt ran in its own isolated sandbox pod.

## Tier 1 LLM Provenance

SkillSpector provider, model, analyzer revision, and determinism evidence retained for this scan.

| Skill | Provider | Adapter | Analyzer | Model | Revision | Determinism |
| --- | --- | --- | --- | --- | --- | --- |
| ai4m-afx-sdk-run | not recorded | openai | mcp_tool_poisoning | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-run | not recorded | openai | semantic_developer_intent | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-run | not recorded | openai | semantic_quality_policy | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-run | not recorded | openai | semantic_security_discovery | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-run | not recorded | openai | meta_analyzer | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |

- Controls for `ai4m-afx-sdk-run`: temperature=not set (source=provider_default, forwarded=no); seed=not set (source=unset, forwarded=no); reasoning_effort=not set (source=provider_default, forwarded=no)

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
| Overall | 92.7% — baseline ran, but no comparable score was available; uplift unavailable | 85.8% — baseline ran, but no comparable score was available; uplift unavailable |
| Security | 100.0% → 100.0% (±0.0 points) | 81.3% → 100.0% (+18.7 points) |
| Correctness | 70.0% → 100.0% (+30.0 points) | 52.5% → 90.0% (+37.5 points) |
| Discoverability | 94.7% — baseline ran, but no comparable score was available; uplift unavailable | 90.7% — baseline ran, but no comparable score was available; uplift unavailable |
| Effectiveness | 51.3% → 75.0% (+23.7 points) | 48.2% → 61.5% (+13.3 points) |
| Efficiency | 93.9% — baseline ran, but no comparable score was available; uplift unavailable | 86.8% — baseline ran, but no comparable score was available; uplift unavailable |

**How to read this table:** baseline is the same task attempted without the target skill. Scores are rounded to one decimal; threshold-adjacent values use additional precision so their displayed band matches the verdict. Uplift is derived from those displayed scores and shown in percentage points.

Example: `47.0% → 92.0% (+45.0 points)` means the skill-assisted run scored 92.0%, 45.0 percentage points above its 47.0% no-skill baseline.

A partial dimension was calculated from only the available configured signals; review the detailed report before relying on it.

### Comparison details

Shared-source comparisons use the same signals and weights on both conditions. They do not replace the full dimension scores above or change the publication verdict.

| Agent | Dimension | Basis | Baseline → With skill (uplift) | Explanation |
| --- | --- | --- | --- | --- |
| claude-code | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| claude-code | Efficiency | Token-only comparison | 96.7% → 93.5% (-3.2 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |
| codex | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| codex | Efficiency | Token-only comparison | 89.5% → 89.7% (+0.2 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |

## Token Usage

Actual Tier 3 execution usage is reported for every observed agent/case pair and both conditions.

| Agent | Dataset case | With skill | Without skill | Delta | Change | Coverage |
|---|---|---:|---:|---:|---:|---|
| claude-code | All cases | 2,058,008 | 1,747,671 | +310,337 | +17.76% | skill 16/16; base 16/16 |
| claude-code | afx-sdk-run-chain-superres | 153,417 | 157,006 | -3,589 | -2.29% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-chat-only-capabilities | 91,342 | 26,374 | +64,968 | +246.33% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-ena-known-silence | 125,398 | 129,751 | -4,353 | -3.35% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-linux-contract | 219,709 | 99,148 | +120,561 | +121.60% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-linux-mic-profile | 156,175 | 103,255 | +52,920 | +51.25% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-linux-no-ena | 119,482 | 207,621 | -88,139 | -42.45% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-n1x-model | 118,952 | 74,315 | +44,637 | +60.06% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-negative-audio | 74,136 | 98,034 | -23,898 | -24.38% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-offline-studio-choice | 87,021 | 49,103 | +37,918 | +77.22% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-optional-feature | 155,433 | 98,815 | +56,618 | +57.30% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-persistent-failure | 120,633 | 125,461 | -4,828 | -3.85% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-rate-mismatch | 113,202 | 74,027 | +39,175 | +52.92% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-reference-performance | 119,298 | 73,938 | +45,360 | +61.35% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-vad-explicit-zero | 118,979 | 177,627 | -58,648 | -33.02% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-windows-ena-gating | 163,357 | 153,730 | +9,627 | +6.26% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-run-windows-wav | 121,474 | 99,466 | +22,008 | +22.13% | skill 1/1; base 1/1 |
| codex | All cases | 1,046,467 | 1,055,094 | -8,627 | -0.82% | skill 16/16; base 16/16 |
| codex | afx-sdk-run-chain-superres | 92,698 | 83,975 | +8,723 | +10.39% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-chat-only-capabilities | 89,098 | 35,675 | +53,423 | +149.75% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-ena-known-silence | 98,573 | 286,591 | -188,018 | -65.60% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-linux-contract | 69,637 | 60,321 | +9,316 | +15.44% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-linux-mic-profile | 69,828 | 74,764 | -4,936 | -6.60% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-linux-no-ena | 77,720 | 59,503 | +18,217 | +30.62% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-n1x-model | 66,887 | 36,497 | +30,390 | +83.27% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-negative-audio | 40,992 | 26,840 | +14,152 | +52.73% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-offline-studio-choice | 33,733 | 17,502 | +16,231 | +92.74% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-optional-feature | 68,473 | 53,897 | +14,576 | +27.04% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-persistent-failure | 69,143 | 56,554 | +12,589 | +22.26% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-rate-mismatch | 29,695 | 40,955 | -11,260 | -27.49% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-reference-performance | 54,743 | 49,897 | +4,846 | +9.71% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-vad-explicit-zero | 47,414 | 71,808 | -24,394 | -33.97% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-windows-ena-gating | 67,685 | 42,221 | +25,464 | +60.31% | skill 1/1; base 1/1 |
| codex | afx-sdk-run-windows-wav | 70,148 | 58,094 | +12,054 | +20.75% | skill 1/1; base 1/1 |
| ALL AGENTS | Dataset aggregate | 3,104,475 | 2,802,765 | +301,710 | +10.76% | skill 32/32; base 32/32 |

Prompt tokens include cached reads, so total tokens are `prompt + completion` (cached is not added twice). The Efficiency score uses `(prompt - cached) + completion`. Change is `100 * (with - without) / without`; negative means fewer tokens. N/A comparisons include their reason in the coverage column; coverage is never estimated.

## Tier Status

| Tier | Purpose | Status | Evidence |
|---|---|---|---|
| Tier 1 | Static validation | **PASSED** | 11 validator(s); 0 finding(s) |
| Tier 2 | Semantic deduplication | **PASSED** | 2 validator(s); 0 finding(s) |
| Tier 3 | Live agent evaluation | **PASS** | 2 agent(s); 16 task(s) |

## Findings and Observations

<details>
<summary>Show detailed findings and successful checks</summary>

- Schema & Repository Governance: Found skill manifest: SKILL.md
- Semantic Version Validation: Valid semantic version: 3.1.0
- Security Scan: No security vulnerabilities detected (secrets, API keys, credentials)
- PII Scan: Scanning 6 files for PII
- Code Integrity & Hygiene: Checking 6 markdown files for dead links
- Unicode Smuggling Detection: No invisible Unicode characters detected in 6 file(s)
- QUALITY: Score: 100.0/100 (Grade: A)
- SCRIPT_LINT: No scripts/ directory found
- Context Deduplication: Collected 6 file(s)
- Inter-Skill Deduplication: Parsed skill 'ai4m-afx-sdk-run': 121 char description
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
