// LLD 06 — Tic-tac-toe for N×N with O(1) win check per move (row/col/diag counters), Player abstraction (human/bot),
// and a perfect-play minimax bot for 3×3. Generalises to "design a board game" (snake & ladder, chess) questions.
import java.util.*;

public class L06_TicTacToe {
    enum Result { IN_PROGRESS, X_WINS, O_WINS, DRAW }
    static final class Board {
        final int n; final char[][] g; private final int[] rows, cols; private int diag, anti, moves; Result result = Result.IN_PROGRESS;
        Board(int n) { this.n = n; g = new char[n][n]; for (char[] r : g) Arrays.fill(r, '.'); rows = new int[n]; cols = new int[n]; }
        Result move(int r, int c, char p) {
            if (result != Result.IN_PROGRESS) throw new IllegalStateException("game over");
            if (r < 0 || c < 0 || r >= n || c >= n || g[r][c] != '.') throw new IllegalArgumentException("invalid move");
            g[r][c] = p; int d = p == 'X' ? 1 : -1; ++moves;
            rows[r] += d; cols[c] += d; if (r == c) diag += d; if (r + c == n - 1) anti += d;
            if (Math.abs(rows[r]) == n || Math.abs(cols[c]) == n || Math.abs(diag) == n || Math.abs(anti) == n) result = p == 'X' ? Result.X_WINS : Result.O_WINS;
            else if (moves == n * n) result = Result.DRAW;
            return result;
        }
        void undo(int r, int c) { int d = g[r][c] == 'X' ? 1 : -1; g[r][c] = '.'; --moves; rows[r] -= d; cols[c] -= d; if (r == c) diag -= d; if (r + c == n - 1) anti -= d; result = Result.IN_PROGRESS; }
    }
    interface Player { int[] nextMove(Board b, char me); }
    static final class ScriptedPlayer implements Player { final Deque<int[]> moves; ScriptedPlayer(int[]... m) { moves = new ArrayDeque<>(List.of(m)); } public int[] nextMove(Board b, char me) { return moves.poll(); } }
    static final class MinimaxBot implements Player {
        public int[] nextMove(Board b, char me) { int best = Integer.MIN_VALUE; int[] mv = null;
            for (int r = 0; r < b.n; ++r) for (int c = 0; c < b.n; ++c) if (b.g[r][c] == '.') { b.move(r, c, me); int s = -score(b, other(me)); b.undo(r, c); if (s > best) { best = s; mv = new int[]{r, c}; } }
            return mv; }
        private static char other(char p) { return p == 'X' ? 'O' : 'X'; }
        private int score(Board b, char toMove) {   // score from toMove's perspective; previous move may have ended the game
            Result res = b.result;
            if (res == Result.DRAW) return 0;
            if (res != Result.IN_PROGRESS) return -1;                 // the opponent just won
            int best = Integer.MIN_VALUE;
            for (int r = 0; r < b.n; ++r) for (int c = 0; c < b.n; ++c) if (b.g[r][c] == '.') { b.move(r, c, toMove); best = Math.max(best, -score(b, other(toMove))); b.undo(r, c); }
            return best;
        }
    }
    static Result play(Board b, Player x, Player o) { char p = 'X'; while (b.result == Result.IN_PROGRESS) { int[] m = (p == 'X' ? x : o).nextMove(b, p); b.move(m[0], m[1], p); p = p == 'X' ? 'O' : 'X'; } return b.result; }

    public static void main(String[] args) {
        Board b = new Board(3); b.move(0, 0, 'X'); b.move(1, 1, 'O'); b.move(0, 1, 'X'); b.move(2, 2, 'O'); assert b.move(0, 2, 'X') == Result.X_WINS;
        try { b.move(2, 0, 'O'); assert false; } catch (IllegalStateException ok) {}
        assert play(new Board(3), new MinimaxBot(), new MinimaxBot()) == Result.DRAW;   // perfect play draws
        Result r = play(new Board(3), new ScriptedPlayer(new int[]{0, 0}, new int[]{2, 2}, new int[]{0, 2}, new int[]{1, 0}, new int[]{2, 1}), new MinimaxBot());
        assert r != Result.X_WINS : "minimax must never lose";
        Board big = new Board(5); for (int i = 0; i < 4; ++i) { big.move(i, 4 - i, 'O'); big.move(i, 0, 'X'); } assert big.move(4, 0, 'O') == Result.O_WINS;
        System.out.println("L06 tic-tac-toe: all checks passed (minimax vs minimax = DRAW)");
    }
}
