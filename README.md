[nitcbase-relational-engine-README.md](https://github.com/user-attachments/files/27566601/nitcbase-relational-engine-README.md)
# NITCbase — Relational Engine

> Part of [NITCbase](https://nitcbase.github.io/) — a Relational Database Management System implementation project by NIT Calicut.

## Overview

This repository contains the implementation of the **relational query engine** of NITCbase — the core layer responsible for managing relations and executing DML operations like search, insert, delete, select, and project on disk-resident data.

## System Architecture

NITCbase follows an eight-layer design. This repo implements the middle layers:

```
┌──────────────────────────────┐
│      Frontend Interface      │
│        Schema Layer          │
├──────────────────────────────┤  ← This repo (Schema + Algebra + Block Access)
│        Algebra Layer         │
│      Block Access Layer      │
├──────────────────────────────┤
│         Cache Layer          │
│        B+ Tree Layer         │
│        Buffer Layer          │
│       Physical Layer         │
└──────────────────────────────┘
```

## Branches

| Branch | Stage | Topic | Hours |
|--------|-------|-------|-------|
| `stage4-linear-search` | Stage 4 | Linear Search on Relations | 12 hrs |
| `stage5-opening-relations` | Stage 5 | Opening Relations | 10 hrs |
| `stage7-insert-records` | Stage 7 | Inserting Records Into Relations | 20 hrs |
| `stage8-create-delete-relations` | Stage 8 | Creating and Deleting Relations | 12 hrs |
| `stage9-select-project` | Stage 9 | Selection and Projection on Relations | 12 hrs |

## What's Implemented

### Stage 4 — Linear Search
- Sequential scan of record blocks to find matching records
- Attribute-based filtering with comparison operators

### Stage 5 — Opening Relations
- Relation open/close lifecycle management
- Loading relation and attribute metadata into cache on open

### Stage 7 — Inserting Records
- Inserting new records into existing relations
- Finding free slots in record blocks and allocating new blocks when needed

### Stage 8 — Creating and Deleting Relations
- DDL operations: `CREATE TABLE` and `DROP TABLE`
- Updating relation and attribute catalogs on disk

### Stage 9 — Selection and Projection
- `SELECT` — filtering records based on conditions
- `PROJECT` — extracting specific attributes from relations into a new relation

## Key Concepts

- **Block Access Layer** — core DML operations on disk-resident relation data
- **Schema Layer** — DDL commands for relation management
- **Algebra Layer** — higher-level select and project query execution
- **Relation Lifecycle** — open, use, close pattern with cache-backed metadata

## Tech Stack

- **Language**: C++
- **Concepts**: Query Execution, Relational Algebra, DDL/DML, Record Management

## Reference

- [NITCbase Official Documentation](https://nitcbase.github.io/)
- [Block Access Layer Design](https://nitcbase.github.io/docs/Design/Block%20Access%20Layer)
- [Schema Layer Design](https://nitcbase.github.io/docs/Design/Schema%20Layer)
- [Algebra Layer Design](https://nitcbase.github.io/docs/Design/Algebra%20Layer)
