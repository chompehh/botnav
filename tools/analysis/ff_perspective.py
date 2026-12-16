#!/usr/bin/env python3
"""Perspective-correct Full Force dueltrack analysis (DuckDB + pandas, runs locally).

Usage:  python tools/analysis/ff_perspective.py [--data ~/ja_analysis/data] [--out ./ff_out] [--type 1]

Design rules (each fixes a bug seen in earlier scripts):
  * One per-player timeline (parent_id, player, t, ha, fp). Own rows give self_*,
    the opponent's rows give enemy_*. Every outcome is an ASOF lookup on the RESPONDER's
    timeline, never the opener's row.
  * NULL HP stays NULL. A missing snapshot is reported as sparse or ended, never as 0.
  * Repeating tokens (grip, drain, pull, push, defense, air, dodge) are reduced to rising edges.
  * Assertions run first; if they fail the tables are not printed.
Only aggregates are written to --out (CSV); share those, not raw rows.
"""
import argparse
from pathlib import Path

import duckdb
import pandas as pd

GAP_EDGE_MS = 300
MAX_SNAP_LAG_MS = 600
WINDOWS = (1500, 2500, 5000)
MIN_N, MIN_PLAYERS = 30, 3

# Counters per opener (Shade's FF manual). 'jump' is any airborne event; crouch-jump
# cannot be told apart until diagnostic D2 has been read.
COUNTERS = {
    "pull": {"pull", "push", "jump", "rage", "absorb"},
    "grip": {"pull", "push", "drain_cast", "rage", "absorb", "protect", "heal", "jump"},
    "drain_cast": {"drain_cast", "pull", "push", "absorb", "jump"},
    "throw": {"evade", "drain_cast", "throw", "absorb"},
    "push": {"pull", "jump", "evade"},
    "swing": {"evade", "push", "pull", "swing"},
}
EDGE_TOKENS = ("grip", "drain_cast", "pull", "push", "defense", "jump", "evade")
EDGE_SQL = "(" + ",".join(f"'{t}'" for t in EDGE_TOKENS) + ")"


def opt(cols, name):
    return f"e.{name}" if name in cols else "NULL"


def summarize(df, keys, player, vals):
    rows = []
    for k, g in df.groupby(keys, dropna=False):
        k = k if isinstance(k, tuple) else (k,)
        n, pl = len(g), g[player].nunique()
        if n < MIN_N or pl < MIN_PLAYERS:
            continue
        row = dict(zip(keys, k))
        row.update(n=n, n_duels=g["parent_id"].nunique(), n_players=pl,
                   max_share=round(g[player].value_counts(normalize=True).iloc[0], 3),
                   weak_3p=(pl == 3))
        for v in vals:
            s = g[v]
            row[v] = round(s.mean(), 2) if s.notna().any() else None
            row[v + "_missing"] = round(s.isna().mean(), 3)
            loo = [g[g[player] != p][v].mean() for p in g[player].unique()]
            loo = [x for x in loo if x == x]
            stable = bool(loo) and (all(x > 0 for x in loo) or all(x < 0 for x in loo))
            row[v + "_lopo"] = "stable" if stable else "FLIPS"
        rows.append(row)
    return pd.DataFrame(rows)


def show(title, df, out, name, sort=None, head=60):
    print(f"\n===== {title} =====")
    if df is None or df.empty:
        print("(no cells with n>=30 and >=3 players)")
        return
    if sort:
        df = df.sort_values(sort, ascending=False)
    print(df.head(head).to_string(index=False))
    df.to_csv(out / f"{name}.csv", index=False)


def build(con, data, duel_type):
    cols = lambda f: {r[0] for r in con.execute(f"DESCRIBE SELECT * FROM read_parquet('{data}/{f}.parquet')").fetchall()}
    ec, sc = cols("events"), cols("sessions")
    type_filter = f"WHERE type = {duel_type}" if "type" in sc else ""
    con.execute(f"""
    CREATE TEMP TABLE ev AS
    SELECT DISTINCT ON (e.parent_id, e.participant_key, e.event_index)
        e.parent_id, e.participant_key, e.participant_kind, e.opponent_key, e.opponent_kind,
        CAST(e.rel_time AS BIGINT) AS t, e.event_index, e.event_type, e.power,
        {opt(ec, 'grounded')} AS grounded, {opt(ec, 'self_footing')} AS self_footing,
        {opt(ec, 'range_bucket')} AS range_bucket,
        e.self_hp + COALESCE(e.self_armor, 0) AS self_ha, e.self_force AS self_fp,
        e.enemy_hp + COALESCE(e.enemy_armor, 0) AS enemy_ha, e.enemy_force AS enemy_fp
    FROM read_parquet('{data}/events.parquet') e
    WHERE e.parent_id IN (SELECT record_id FROM read_parquet('{data}/sessions.parquet') {type_filter})
    ORDER BY e.parent_id, e.participant_key, e.event_index;
    """)
    con.execute("""
    CREATE TEMP TABLE tl AS
    SELECT DISTINCT ON (parent_id, player, t) parent_id, player, t, ha, fp FROM (
        SELECT parent_id, participant_key AS player, t, self_ha AS ha, self_fp AS fp FROM ev WHERE self_ha IS NOT NULL
        UNION ALL
        SELECT parent_id, opponent_key AS player, t, enemy_ha AS ha, enemy_fp AS fp FROM ev WHERE enemy_ha IS NOT NULL
    ) ORDER BY parent_id, player, t;
    CREATE TEMP TABLE duel_end AS SELECT parent_id, player, MAX(t) AS t_end FROM tl GROUP BY 1, 2;
    """)
    con.execute(f"""
    CREATE TEMP TABLE tok_raw AS
    SELECT parent_id, participant_key AS actor, participant_kind AS actor_kind,
           opponent_key AS other, opponent_kind AS other_kind, t, event_index, range_bucket,
           CASE
             WHEN event_type = 'force' AND power = 0 THEN 'push'
             WHEN event_type = 'force' AND power = 1 THEN 'pull'
             WHEN event_type = 'force' AND power = 2 THEN 'grip'
             WHEN event_type = 'force' AND power = 3 THEN 'drain_cast'
             WHEN event_type = 'force' AND power = 4 THEN 'rage'
             WHEN event_type = 'force' AND power = 5 THEN 'absorb'
             WHEN event_type = 'force' AND power = 6 THEN 'protect'
             WHEN event_type = 'force' AND power = 7 THEN 'heal'
             WHEN event_type = 'throw_start' THEN 'throw'
             WHEN event_type = 'swing_start' THEN 'swing'
             WHEN event_type = 'dodge' THEN 'evade'
             WHEN event_type = 'defense' THEN 'defense'
             WHEN event_type = 'air' AND grounded = 0 THEN 'jump'
             WHEN event_type = 'knockdown' THEN 'knockdown'
           END AS token
    FROM ev;
    CREATE TEMP TABLE tok AS
    SELECT * EXCLUDE (gap) FROM (
        SELECT *, t - LAG(t) OVER (PARTITION BY parent_id, actor, token ORDER BY t, event_index) AS gap
        FROM tok_raw WHERE token IS NOT NULL
    ) WHERE token NOT IN {EDGE_SQL} OR gap IS NULL OR gap >= {GAP_EDGE_MS};
    """)


def diagnostics(con):
    q = lambda s: con.execute(s).fetchdf().to_string(index=False)
    print("\n===== D1 event_type counts =====")
    print(q("SELECT event_type, COUNT(*) n FROM ev GROUP BY 1 ORDER BY n DESC"))
    print("\n===== D2 'air' events by grounded/self_footing (read before trusting crouch-jump) =====")
    print(q("SELECT grounded, self_footing, COUNT(*) n FROM ev WHERE event_type='air' GROUP BY 1,2 ORDER BY n DESC"))
    print("\n===== D3 token counts before/after rising-edge dedupe =====")
    print(q("""SELECT r.token, r.n AS raw_n, COALESCE(k.n, 0) AS edge_n
        FROM (SELECT token, COUNT(*) n FROM tok_raw WHERE token IS NOT NULL GROUP BY 1) r
        LEFT JOIN (SELECT token, COUNT(*) n FROM tok GROUP BY 1) k USING (token) ORDER BY r.n DESC"""))
    print("\n===== D4 timeline density (ms between snapshots per player) =====")
    print(q("""SELECT ROUND(MEDIAN(d),1) med_gap_ms, ROUND(QUANTILE_CONT(d,0.9),1) p90_gap_ms FROM (
          SELECT t - LAG(t) OVER (PARTITION BY parent_id, player ORDER BY t) d FROM tl) WHERE d IS NOT NULL"""))


def openers(con):
    con.execute("""
    CREATE TEMP TABLE op0 AS
    SELECT ROW_NUMBER() OVER () AS oid, parent_id, actor AS opener, other AS responder,
           actor_kind, other_kind, t AS t0, token AS opener_tok, range_bucket
    FROM tok WHERE token IN ('pull','grip','drain_cast','throw','push','swing');
    """)
    n0 = con.execute("SELECT COUNT(*) FROM op0").fetchone()[0]
    joins, cols = [], []
    for w in WINDOWS:
        joins.append(f"""ASOF LEFT JOIN tl r{w} ON r{w}.parent_id = o.parent_id AND r{w}.player = o.responder
                         AND r{w}.t <= o.t0 + {w}""")
        good = f"r{w}.t > o.t0 AND o.t0 + {w} - r{w}.t <= {MAX_SNAP_LAG_MS}"
        cols.append(f"""CASE WHEN {good} THEN r{w}.ha END AS ha{w}, CASE WHEN {good} THEN r{w}.fp END AS fp{w},
                        CASE WHEN o.t0 + {w} > de.t_end THEN 'ended' WHEN {good} THEN 'ok' ELSE 'sparse' END AS st{w}""")
    con.execute(f"""
    CREATE TEMP TABLE op1 AS
    SELECT o.*, r0.ha AS ha0, r0.fp AS fp0, o.t0 - r0.t AS lag0, {", ".join(cols)}
    FROM op0 o
    ASOF JOIN tl r0 ON r0.parent_id = o.parent_id AND r0.player = o.responder AND r0.t <= o.t0
    JOIN duel_end de ON de.parent_id = o.parent_id AND de.player = o.responder
    {" ".join(joins)};
    """)
    n1 = con.execute("SELECT COUNT(*) FROM op1").fetchone()[0]
    con.execute("""
    CREATE TEMP TABLE op2 AS
    SELECT oid, rx_tok, rx_ms FROM (
        SELECT o.oid, x.token AS rx_tok, x.t - o.t0 AS rx_ms,
               ROW_NUMBER() OVER (PARTITION BY o.oid ORDER BY x.t, x.event_index) AS rn
        FROM op1 o LEFT JOIN tok x
          ON x.parent_id = o.parent_id AND x.actor = o.responder AND x.t > o.t0 AND x.t <= o.t0 + 1500
             AND x.token <> 'knockdown'
    ) WHERE rn = 1;
    """)
    return n0, n1


def assertions(df, n0, n1):
    ok = True
    print("\n===== ASSERTIONS =====")
    print(f"A1 opener rows before/after ASOF joins: {n0} / {n1} (drop = no responder snapshot)")
    same = int((df["opener"] == df["responder"]).sum())
    print(f"A2 opener == responder rows: {same} (must be 0)")
    ok &= same == 0
    print(f"A3 median lag of responder snapshot before opener (ms): {df['lag0'].median()} (want < 300)")
    for tok in ("grip", "drain_cast", "throw"):
        d = df[(df.opener_tok == tok) & df.ha1500.notna()]
        m = (d.ha1500 - d.ha0).median() if len(d) else float("nan")
        print(f"A4 {tok}: median RESPONDER ha change at +1500ms = {m} (should be <= 0)")
        if m == m and m > 3:
            ok = False
    print("ASSERTIONS", "PASS" if ok else "FAIL - perspective still wrong, do not trust tables")
    return ok


def reaction_tables(df, out):
    df = df.copy()
    df["direction"] = ["bot_opens" if a == 0 else ("human_opens_vs_bot" if o == 0 else "h_vs_h")
                       for a, o in zip(df.actor_kind, df.other_kind)]
    df["rx_class"] = ["no_action" if rx is None or rx != rx else
                      ("defense_event" if rx == "defense" else (rx if rx in COUNTERS.get(op, ()) else "other_action"))
                      for rx, op in zip(df.rx_tok, df.opener_tok)]
    df["rx_time"] = pd.cut(df.rx_ms, [0, 400, 800, 1500], labels=["lt400", "400_800", "800_1500"]).astype(object).fillna("none")
    df["fp_band"] = pd.cut(df.fp0, [-1, 19.9, 40, 60, 1000], labels=["lt20", "20_40", "40_60", "gt60"]).astype(object)
    for w in WINDOWS:
        df[f"dha{w}"] = df[f"ha{w}"] - df.ha0
        df[f"dfp{w}"] = df[f"fp{w}"] - df.fp0
    df["ended2500"] = (df.st2500 == "ended").astype(float)
    vals = ["dha1500", "dfp1500", "dha2500", "dfp2500", "dha5000", "dfp5000", "ended2500"]
    t1 = summarize(df, ["direction", "opener_tok", "fp_band", "rx_class"], "responder", vals)
    if not t1.empty:
        base = t1[t1.rx_class == "no_action"].set_index(["direction", "opener_tok", "fp_band"])[["dha2500", "dfp2500"]]
        t1 = t1.join(base.add_prefix("noact_"), on=["direction", "opener_tok", "fp_band"])
        t1["dha2500_vs_noact"] = (t1.dha2500 - t1.noact_dha2500).round(2)
        t1["dfp2500_vs_noact"] = (t1.dfp2500 - t1.noact_dfp2500).round(2)
    show("R1 responder reaction within opener (RESPONDER HA/FP deltas; _vs_noact = vs no logged action)", t1, out, "r1_reactions", sort=["n"])
    counters = set().union(*COUNTERS.values()) | {"no_action"}
    t2 = summarize(df[df.rx_class.isin(counters)], ["direction", "opener_tok", "rx_class", "rx_time"], "responder", vals)
    show("R2 same, split by reaction-time bucket", t2, out, "r2_reaction_time", sort=["n"])


def chains(con, out):
    con.execute(f"""
    CREATE TEMP TABLE seq AS
    SELECT *, SUM(brk) OVER (PARTITION BY parent_id ORDER BY t, event_index, actor) AS chain_id FROM (
        SELECT *, CASE WHEN LAG(t) OVER w IS NULL OR t - LAG(t) OVER w > 2000 THEN 1 ELSE 0 END AS brk
        FROM tok WHERE token IS NOT NULL
        WINDOW w AS (PARTITION BY parent_id ORDER BY t, event_index, actor)
    );
    CREATE TEMP TABLE gram AS
    SELECT parent_id, actor AS p1, other AS p2, actor_kind AS k1, other_kind AS k2,
           'X:' || token
           || ' ' || CASE WHEN LEAD(actor, 1) OVER w = actor THEN 'X:' ELSE 'Y:' END || LEAD(token, 1) OVER w
           || ' ' || CASE WHEN LEAD(actor, 2) OVER w = actor THEN 'X:' ELSE 'Y:' END || LEAD(token, 2) OVER w AS gram,
           LEAD(t, 2) OVER w AS t_last
    FROM seq WINDOW w AS (PARTITION BY parent_id, chain_id ORDER BY t, event_index, actor);
    CREATE TEMP TABLE gram_o AS
    SELECT g.parent_id, g.p1, g.k1, g.k2, g.gram,
           a0.ha AS x_ha0, a0.fp AS x_fp0, b0.ha AS y_ha0, b0.fp AS y_fp0,
           CASE WHEN a1.t > g.t_last AND g.t_last + 1500 - a1.t <= {MAX_SNAP_LAG_MS} THEN a1.ha END AS x_ha1,
           CASE WHEN a1.t > g.t_last AND g.t_last + 1500 - a1.t <= {MAX_SNAP_LAG_MS} THEN a1.fp END AS x_fp1,
           CASE WHEN b1.t > g.t_last AND g.t_last + 1500 - b1.t <= {MAX_SNAP_LAG_MS} THEN b1.ha END AS y_ha1,
           CASE WHEN b1.t > g.t_last AND g.t_last + 1500 - b1.t <= {MAX_SNAP_LAG_MS} THEN b1.fp END AS y_fp1
    FROM (SELECT * FROM gram WHERE t_last IS NOT NULL AND gram LIKE '%:%:%' AND p2 IS NOT NULL) g
    ASOF JOIN tl a0 ON a0.parent_id = g.parent_id AND a0.player = g.p1 AND a0.t <= g.t_last
    ASOF JOIN tl b0 ON b0.parent_id = g.parent_id AND b0.player = g.p2 AND b0.t <= g.t_last
    ASOF LEFT JOIN tl a1 ON a1.parent_id = g.parent_id AND a1.player = g.p1 AND a1.t <= g.t_last + 1500
    ASOF LEFT JOIN tl b1 ON b1.parent_id = g.parent_id AND b1.player = g.p2 AND b1.t <= g.t_last + 1500;
    """)
    df = con.execute("SELECT * FROM gram_o").fetchdf()
    if df.empty:
        print("\n(no 3-grams)")
        return
    df["direction"] = ["h_vs_h" if a != 0 and b != 0 else "has_bot" for a, b in zip(df.k1, df.k2)]
    df["x_dha"], df["y_dha"] = df.x_ha1 - df.x_ha0, df.y_ha1 - df.y_ha0
    df["x_dfp"], df["y_dfp"] = df.x_fp1 - df.x_fp0, df.y_fp1 - df.y_fp0
    df["net_ha"], df["net_fp"] = df.x_dha - df.y_dha, df.x_dfp - df.y_dfp
    t = summarize(df, ["direction", "gram"], "p1", ["x_dha", "y_dha", "x_dfp", "y_dfp", "net_ha", "net_fp"])
    show("S1 3-grams (X = first mover, Y = other; edge-deduped; outcomes over 1500ms after 3rd token)", t, out, "s1_grams_by_n", sort=["n"])
    if not t.empty:
        t["abs_net"] = t.net_ha.abs()
        show("S2 3-grams with largest X-vs-Y HA gap (check max_share and _lopo)", t, out, "s2_grams_by_gap", sort=["abs_net"], head=40)


def raw_chains(con, k=10):
    print("\n===== H1 ten raw chains (hand-check against g_account.c) =====")
    ids = con.execute(f"""SELECT parent_id, chain_id FROM seq GROUP BY 1,2 HAVING COUNT(*) BETWEEN 6 AND 14
                          ORDER BY HASH(parent_id, chain_id) LIMIT {k}""").fetchall()
    for pid, cid in ids:
        print(f"\n-- duel {pid} chain {cid}")
        print(con.execute("""
            SELECT s.t, s.actor, s.actor_kind AS kind, s.token,
                   (SELECT ha FROM tl WHERE parent_id=s.parent_id AND player=s.actor AND t<=s.t ORDER BY t DESC LIMIT 1) AS actor_ha,
                   (SELECT fp FROM tl WHERE parent_id=s.parent_id AND player=s.actor AND t<=s.t ORDER BY t DESC LIMIT 1) AS actor_fp,
                   (SELECT ha FROM tl WHERE parent_id=s.parent_id AND player=s.other AND t<=s.t ORDER BY t DESC LIMIT 1) AS other_ha,
                   (SELECT fp FROM tl WHERE parent_id=s.parent_id AND player=s.other AND t<=s.t ORDER BY t DESC LIMIT 1) AS other_fp
            FROM seq s WHERE s.parent_id = ? AND s.chain_id = ? ORDER BY s.t, s.event_index""", [pid, cid]).fetchdf().to_string(index=False))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default=str(Path.home() / "ja_analysis/data"))
    ap.add_argument("--out", default="ff_out")
    ap.add_argument("--type", type=int, default=1, help="duel type (1 full force, 0 saber only)")
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    con = duckdb.connect()
    build(con, a.data, a.type)
    diagnostics(con)
    n0, n1 = openers(con)
    df = con.execute("SELECT o.*, x.rx_tok, x.rx_ms FROM op1 o JOIN op2 x USING (oid)").fetchdf()
    if not assertions(df, n0, n1):
        return
    reaction_tables(df, out)
    chains(con, out)
    raw_chains(con)


if __name__ == "__main__":
    main()
