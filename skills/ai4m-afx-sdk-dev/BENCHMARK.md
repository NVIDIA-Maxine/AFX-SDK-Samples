# Skill Benchmark: ai4m-afx-sdk-dev

> ✅ **Overall verdict: PASS — Recommended for publication**

## Publication Recommendation

Recommended for publication based on the completed evaluation evidence in this report.

## Evaluation Metadata

- Skill: `ai4m-afx-sdk-dev`
- Validation status: `passed`
- Evaluation date: 2026-12-08
- Evaluator version: `1.6.15`
- Agents: Claude Code (`aws/anthropic/bedrock-claude-opus-5-5`), Codex (`openai/openai/gpt-6.1-sol`)
- Tasks: 17 evaluation tasks (16 positive, 1 negative)
- Dataset digest: `sha256:82f642bffd6ddc8eaec27b942139b2e7417d0b604a176ff883328607c66ec322` (skill-evaluator-dataset-snapshot/1)
- Attempts per task: 1
- Environment: `k8s-sandbox`
- Tier 2 evidence: required for publication
- Tier 3 evidence: required for publication
- Tier 3 run ID: `20261208_090656_289_5c3c5100c2e4`
- Source digest: `sha256:93ff4799b300963f33ff3e0fbee3ea516cc2a6ff18790c63b64a4cd0c7b421c7` (skill-evaluator-source-tree/2)
- To reproduce this CI attempt policy, pass `--n-attempts 1 --no-stop-on-pass` to override `evals/config.yml`.

Each task attempt ran in its own isolated sandbox pod.

## Tier 1 LLM Provenance

SkillSpector provider, model, analyzer revision, and determinism evidence retained for this scan.

| Skill | Provider | Adapter | Analyzer | Model | Revision | Determinism |
| --- | --- | --- | --- | --- | --- | --- |
| ai4m-afx-sdk-dev | not recorded | openai | mcp_tool_poisoning | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-dev | not recorded | openai | semantic_developer_intent | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-dev | not recorded | openai | semantic_quality_policy | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-dev | not recorded | openai | semantic_security_discovery | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |
| ai4m-afx-sdk-dev | not recorded | openai | meta_analyzer | `aws/anthropic/bedrock-claude-opus-5-5` | `2.13.5` | nondeterministic / provider_defaults |

- Controls for `ai4m-afx-sdk-dev`: temperature=not set (source=provider_default, forwarded=no); seed=not set (source=unset, forwarded=no); reasoning_effort=not set (source=provider_default, forwarded=no)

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
| Overall | 92.2% — baseline ran, but no comparable score was available; uplift unavailable | 86.1% — baseline ran, but no comparable score was available; uplift unavailable |
| Security | 100.0% → 100.0% (±0.0 points) | 82.4% → 94.1% (+11.7 points) |
| Correctness | 62.4% → 97.7% (+35.3 points) | 50.6% → 91.8% (+41.2 points) |
| Discoverability | 97.2% — baseline ran, but no comparable score was available; uplift unavailable | 90.9% — baseline ran, but no comparable score was available; uplift unavailable |
| Effectiveness | 47.1% → 73.5% (+26.4 points) | 37.5% → 69.4% (+31.9 points) |
| Efficiency | 92.7% — baseline ran, but no comparable score was available; uplift unavailable | 84.2% — baseline ran, but no comparable score was available; uplift unavailable |

**How to read this table:** baseline is the same task attempted without the target skill. Scores are rounded to one decimal; threshold-adjacent values use additional precision so their displayed band matches the verdict. Uplift is derived from those displayed scores and shown in percentage points.

Example: `47.0% → 92.0% (+45.0 points)` means the skill-assisted run scored 92.0%, 45.0 percentage points above its 47.0% no-skill baseline.

A partial dimension was calculated from only the available configured signals; review the detailed report before relying on it.

### Comparison details

Shared-source comparisons use the same signals and weights on both conditions. They do not replace the full dimension scores above or change the publication verdict.

| Agent | Dimension | Basis | Baseline → With skill (uplift) | Explanation |
| --- | --- | --- | --- | --- |
| claude-code | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| claude-code | Efficiency | Token-only comparison | 96.0% → 91.9% (-4.1 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |
| codex | Discoverability | Dimension comparison | N/A | Discoverability is not applicable to the no-skill baseline; there is no installed skill to discover. |
| codex | Efficiency | Token-only comparison | 91.6% → 89.2% (-2.4 points) | Only Token Efficiency is comparable; the full dimension scores use different evaluator sources. |

## Token Usage

Actual Tier 3 execution usage is reported for every observed agent/case pair and both conditions.

| Agent | Dataset case | With skill | Without skill | Delta | Change | Coverage |
|---|---|---:|---:|---:|---:|---|
| claude-code | All cases | 2,852,774 | 2,028,390 | +824,384 | +40.64% | skill 17/17; base 17/17 |
| claude-code | afx-sdk-dev-chat-only-capabilities | 204,260 | 98,308 | +105,952 | +107.78% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-custom-wav-io | 230,510 | 126,091 | +104,419 | +82.81% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-destroy-error-ownership | 90,641 | 100,836 | -10,195 | -10.11% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-ena-diagnostics | 157,524 | 98,217 | +59,307 | +60.38% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-gpu-context-policy | 89,955 | 76,206 | +13,749 | +18.04% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-linux-batch-count | 198,533 | 98,972 | +99,561 | +100.60% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-linux-reset | 233,262 | 391,491 | -158,229 | -40.42% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-logger-target | 122,967 | 99,461 | +23,506 | +23.63% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-missing-runtime | 223,121 | 98,192 | +124,929 | +127.23% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-n1x-build | 201,854 | 125,407 | +76,447 | +60.96% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-negative-python | 119,964 | 141,261 | -21,297 | -15.08% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-reset-forbidden-recreate-documented | 193,456 | 98,832 | +94,624 | +95.74% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-reset-unsupported | 230,555 | 129,203 | +101,352 | +78.44% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-review-only-no-build | 121,766 | 122,625 | -859 | -0.70% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-superres-buffers | 155,639 | 75,659 | +79,980 | +105.71% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-two-call-sizing | 122,396 | 49,467 | +72,929 | +147.43% | skill 1/1; base 1/1 |
| claude-code | afx-sdk-dev-unsupported-chain | 156,371 | 98,162 | +58,209 | +59.30% | skill 1/1; base 1/1 |
| codex | All cases | 1,393,442 | 871,462 | +521,980 | +59.90% | skill 17/17; base 17/17 |
| codex | afx-sdk-dev-chat-only-capabilities | 48,734 | 40,831 | +7,903 | +19.36% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-custom-wav-io | 215,735 | 93,464 | +122,271 | +130.82% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-destroy-error-ownership | 53,443 | 40,803 | +12,640 | +30.98% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-ena-diagnostics | 93,429 | 54,691 | +38,738 | +70.83% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-gpu-context-policy | 78,717 | 49,120 | +29,597 | +60.25% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-linux-batch-count | 78,110 | 45,163 | +32,947 | +72.95% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-linux-reset | 92,359 | 45,076 | +47,283 | +104.90% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-logger-target | 50,991 | 41,141 | +9,850 | +23.94% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-missing-runtime | 70,210 | 41,427 | +28,783 | +69.48% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-n1x-build | 73,653 | 31,326 | +42,327 | +135.12% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-negative-python | 107,283 | 127,354 | -20,071 | -15.76% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-reset-forbidden-recreate-documented | 96,031 | 56,271 | +39,760 | +70.66% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-reset-unsupported | 115,423 | 58,274 | +57,149 | +98.07% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-review-only-no-build | 43,469 | 40,684 | +2,785 | +6.85% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-superres-buffers | 56,986 | 39,237 | +17,749 | +45.24% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-two-call-sizing | 68,563 | 21,619 | +46,944 | +217.14% | skill 1/1; base 1/1 |
| codex | afx-sdk-dev-unsupported-chain | 50,306 | 44,981 | +5,325 | +11.84% | skill 1/1; base 1/1 |
| ALL AGENTS | Dataset aggregate | 4,246,216 | 2,899,852 | +1,346,364 | +46.43% | skill 34/34; base 34/34 |

Prompt tokens include cached reads, so total tokens are `prompt + completion` (cached is not added twice). The Efficiency score uses `(prompt - cached) + completion`. Change is `100 * (with - without) / without`; negative means fewer tokens. N/A comparisons include their reason in the coverage column; coverage is never estimated.

## Tier Status

| Tier | Purpose | Status | Evidence |
|---|---|---|---|
| Tier 1 | Static validation | **PASSED** | 11 validator(s); 0 finding(s) |
| Tier 2 | Semantic deduplication | **PASSED** | 2 validator(s); 0 finding(s) |
| Tier 3 | Live agent evaluation | **PASS** | 2 agent(s); 17 task(s) |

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
- Inter-Skill Deduplication: Parsed skill 'ai4m-afx-sdk-dev': 127 char description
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
