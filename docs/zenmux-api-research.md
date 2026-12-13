# ZenMux API research

Reviewed the public documentation and performed read-only smoke tests on 2026-12-13. This is a design reference, not an implementation commitment.

**ZenGadget API origin:** `https://zenmux.dev`. The `zenmux.ai` links below are documentation references only. Send credentials only to the configured HTTPS origin and do not follow redirects with credentials.

## Account data

The paths below are relative to `/api/v1/management/`.

| Endpoint | Data and potential use |
| --- | --- |
| [`subscription/detail`](https://zenmux.ai/docs/api/platform/subscription-detail.html) | Plan, expiry, account status, Flow rates, and rolling 5-hour and 7-day quota usage and reset times. The monthly quota only exposes caps. `remaining_resets` counts early resets left in the subscription cycle, not time until natural reset. |
| [`payg/balance`](https://zenmux.ai/docs/api/platform/payg-balance.html) | Total PAYG balance, top-up credits and bonus credits. |
| [`usage`](https://zenmux.ai/docs/api/platform/account-usage.html) | Personal request and token counts by time, model or API key, with billing-type filters. Also supports performance and provider analysis. Use the hourly series for a request chart and model-grouped counts for a personal usage ranking. |
| [`cost`](https://zenmux.ai/docs/api/platform/account-cost.html) | Personal cost summaries and breakdowns. Filter `metered,fallbackMetered` for PAYG charges or `fallbackMetered` alone for subscription fallback charges. Subscription costs are USD reference values, not actual charges. |
| [`flow_rate`](https://zenmux.ai/docs/api/platform/flow-rate.html) | Base and effective USD per Flow. Already included in subscription detail, so no separate poll is needed for the quota page. |
| [`generation`](https://zenmux.ai/docs/api/platform/get-generation.html) | Look up one known generation ID for metering and diagnostics. Uses an inference API key; billing fields are available only with a PAYG key. Not a list of recent requests or sessions. |

The quota screen can show 5-hour remaining quota and a local countdown, with a 7-day warning or secondary readout. If `resets_at` is null, show that the window has not started. The account screen can show PAYG balance and today's PAYG charges, with fallback charges labeled separately. The trend screen can combine hourly request counts across the relevant dates for a rolling 24-hour chart. Verify time-bucket boundaries before labeling it local time. `usage` and `cost` encode non-null numeric values as decimal strings; preserve unavailable data as unknown rather than zero. After a refresh failure, retain the last data with a stale indicator.

These endpoints do not expose active session count, personal Agent runtime state, or per-model quota allocations. A personal model share page would show actual usage, and should label its denominator (requests or tokens).

### Live smoke test on `zenmux.dev`

All requests were authenticated `GET`s under `/api/v1/management/`. The key was supplied via `ZENMUX_PLATFORM_KEY`; no key, account values, or raw responses were saved.

| Endpoint | Verified behavior |
| --- | --- |
| `subscription/detail` | HTTP 200 with both quota windows, remaining Flow, usage percentage and reset timestamps. |
| `payg/balance` | HTTP 200 with `currency`, `total_credits`, `top_up_credits` and `bonus_credits`. |
| `usage` | HTTP 200 with `type=usage&query_dimension=BIZ_DT&query_time=YYYYMMDD`. Both dates tested returned per-model `requestCounts` and hourly `bizTime` in `YYYYMMDDHH` format. The billing time zone and meaning of omitted hours still need confirmation. |
| `cost` | HTTP 200 with `type=cost&query_dimension=BIZ_DT&query_time=YYYYMMDD&bill_types=metered,fallbackMetered`. Omitting `type` gave HTTP 400. The PAYG filter changed the result; an invalid billing type was rejected. The filtered response had `summary.totalCost: null` but numeric-string `modelCost` and `agentCost`; do not treat the total as zero or infer its definition. |

## Platform statistics

Routes under `/api/v1/management/statistics/` return platform aggregates, not personal account usage. They are aggregated daily, with the latest available data from the previous day (T−1).

| Endpoints | Data |
| --- | --- |
| [`leaderboard`](https://zenmux.ai/docs/api/platform/statistics-leaderboard.html), [`trending`](https://zenmux.ai/docs/api/platform/statistics-trending.html) | Model rankings by usage volume or growth momentum. |
| [`timeseries`](https://zenmux.ai/docs/api/platform/statistics-timeseries.html), [`model_usage`](https://zenmux.ai/docs/api/platform/statistics-model-usage.html) | Multi-model or single-model historical usage. |
| [`market_share`](https://zenmux.ai/docs/api/platform/statistics-market-share.html) | Provider volumes by time bucket; derive each provider's share from that bucket's total. |
| [`performance`](https://zenmux.ai/docs/api/platform/statistics-performance.html) | Rankings by throughput, time to first token, or cache hit rate. |
| [`apps/leaderboard`](https://zenmux.ai/docs/api/platform/statistics-app-leaderboard.html), [`apps/trending`](https://zenmux.ai/docs/api/platform/statistics-app-trending.html) | Platform-wide usage and momentum for apps and agents, not a user's active agents. |

If added later, put these on a separately labeled platform page and refresh them less often than account data.

## OAuth PKCE feasibility

ZenMux's [OAuth PKCE guide](https://zenmux.ai/docs/best-practices/oauth-pkce.html) describes browser-based Authorization Code + PKCE for local clients. The official integrations request `inference:invoke` for model calls and `offline_access` to refresh the sign-in session. Neither grants documented management access. New OAuth clients require registration with ZenMux; no read-only management scope for these routes is documented.

`subscription/detail`, `payg/balance`, `flow_rate`, and the platform statistics document Management API Key authentication. Personal `usage` and `cost` explicitly reject OAuth access tokens and organization Management API Keys; they require a directly created personal Management API Key. Do not assume an inference OAuth token can replace that key.

For a personal prototype, keep the Management API Key on a trusted companion service, outside the repository and firmware. The displays should retrieve only the readout fields through an authenticated connection. A portable display needs a way to reach the companion to refresh; otherwise it can show cached data labeled as stale. Keep firmware work on mock data until the connection is needed.

If ZenMux later documents or approves management OAuth, ask for read-only access to the specific endpoints above and register a ZenGadget OAuth client. Have the companion handle browser login and refresh tokens, and verify each endpoint with that grant before replacing the Management API Key. The guide's `127.0.0.1` callback lands on the machine running the browser, not on a separate ESP32.
