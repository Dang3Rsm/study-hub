# Practice tools

## Flashcards (`flashcards.html`)
Every fact from `remember/*.html` as a card, scheduled by spaced repetition (Leitner boxes: a known card returns after 1, 3, 7, 14 and 30 days; a missed card returns the same day). Keys: Space shows the answer, 1 = missed, 2 = got it. Progress is stored with your page marks, so it is backed up and synced with them.

The deck is generated: after editing a remember sheet run `python3 practice/cards_build.py`.

## PYQ tracker (`pyq_tracker.html`)
Log every previous-year question you solve from your booklet (year, question number, subject, result, mistake type, time). It shows accuracy per subject, mistake-type counts, an error log of questions to re-solve, and your mock-test scores. "Copy everything as CSV" exports the log for a spreadsheet.

## Numerical drills (`drills.py`)
Random questions with worked solutions, plain Python 3:

```
python3 practice/drills.py            # menu
python3 practice/drills.py mix 20     # 20 mixed questions
python3 practice/drills.py subnet 10  # one topic
python3 practice/drills.py --list     # topics
```

Topics: cache address split and tag directory, pipeline speedup, cache access time, base conversion, two's complement, IEEE 754, CPU scheduling, page replacement, page table size, TLB access time, disk scheduling, subnetting, CRC, stop-and-wait / sliding window, TCP congestion window, Master theorem.
