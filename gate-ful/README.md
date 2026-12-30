# gate-ful: GATE CS/IT 2027 preparation

Open `index.html` in a browser. Everything is plain HTML (no CSS, no build step) with a small JavaScript progress tracker.

- `start/`: the exam, strategy, roadmap (6-week sprint or full year) and study method. Read first.
- `readings/`: one complete beginner-friendly reading per subject (14 subjects).
- `remember/`: facts to memorise per subject, plus `00_universal.html` for facts used everywhere.
- `questions/`: important solved questions per subject in GATE format (MCQ/MSQ/NAT), every numerical answer checked by computation.
- `practice/`: flashcards (spaced repetition), a PYQ tracker for your offline booklet, and `drills.py` for random numericals.
- `progress.html`: your progress dashboard (read/review marks, review queue, backup, sync between devices).

## Maintenance

After adding or renaming pages, run:

```
python3 progress_build.py          # refresh the tracker's list of pages
python3 practice/cards_build.py    # rebuild flashcards from remember/*.html
python3 practice/drills.py --self-test
```

Check the official GATE 2027 website for dates and the current syllabus.
