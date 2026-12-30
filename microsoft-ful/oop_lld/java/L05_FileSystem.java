// LLD 05 — In-memory file system (Composite pattern): mkdir -p, ls, write/append, read, size (recursive), delete, find by extension.
// Directory and File share the Node interface so tree operations recurse uniformly.
import java.util.*;

public class L05_FileSystem {
    static abstract sealed class Node permits Dir, FileNode { final String name; Node(String n) { name = n; } abstract long size(); }
    static final class Dir extends Node { final TreeMap<String, Node> children = new TreeMap<>(); Dir(String n) { super(n); }
        long size() { return children.values().stream().mapToLong(Node::size).sum(); } }
    static final class FileNode extends Node { final StringBuilder content = new StringBuilder(); FileNode(String n) { super(n); } long size() { return content.length(); } }

    static final class FileSystem {
        private final Dir root = new Dir("");
        private static List<String> parts(String path) { List<String> p = new ArrayList<>(); for (String s : path.split("/")) if (!s.isEmpty()) p.add(s); return p; }
        private Dir walkDirs(List<String> ps, boolean create) {
            Dir d = root;
            for (String p : ps) {
                Node n = d.children.get(p);
                if (n == null) { if (!create) throw new NoSuchElementException(p); n = new Dir(p); d.children.put(p, n); }
                if (!(n instanceof Dir nd)) throw new IllegalStateException(p + " is a file"); d = nd;
            }
            return d;
        }
        void mkdir(String path) { walkDirs(parts(path), true); }
        List<String> ls(String path) {
            List<String> ps = parts(path); if (ps.isEmpty()) return new ArrayList<>(root.children.keySet());
            Dir parent = walkDirs(ps.subList(0, ps.size() - 1), false); Node n = parent.children.get(ps.get(ps.size() - 1));
            if (n == null) throw new NoSuchElementException(path);
            return n instanceof Dir d ? new ArrayList<>(d.children.keySet()) : List.of(n.name);
        }
        void append(String path, String data) {
            List<String> ps = parts(path); Dir parent = walkDirs(ps.subList(0, ps.size() - 1), true); String name = ps.get(ps.size() - 1);
            Node n = parent.children.computeIfAbsent(name, FileNode::new);
            if (!(n instanceof FileNode f)) throw new IllegalStateException(path + " is a directory"); f.content.append(data);
        }
        String read(String path) { List<String> ps = parts(path); Node n = walkDirs(ps.subList(0, ps.size() - 1), false).children.get(ps.get(ps.size() - 1));
            if (!(n instanceof FileNode f)) throw new NoSuchElementException(path); return f.content.toString(); }
        long size(String path) { List<String> ps = parts(path); if (ps.isEmpty()) return root.size(); return walkDirs(ps.subList(0, ps.size() - 1), false).children.get(ps.get(ps.size() - 1)).size(); }
        boolean delete(String path) { List<String> ps = parts(path); return walkDirs(ps.subList(0, ps.size() - 1), false).children.remove(ps.get(ps.size() - 1)) != null; }
        List<String> find(String ext) { List<String> out = new ArrayList<>(); dfs(root, "", ext, out); return out; }
        private void dfs(Node n, String prefix, String ext, List<String> out) {
            if (n instanceof FileNode && n.name.endsWith(ext)) out.add(prefix);
            if (n instanceof Dir d) d.children.values().forEach(c -> dfs(c, prefix + "/" + c.name, ext, out));
        }
    }

    public static void main(String[] args) {
        FileSystem fs = new FileSystem();
        fs.mkdir("/a/b/c"); fs.append("/a/b/c/notes.txt", "hello"); fs.append("/a/b/c/notes.txt", " world"); fs.append("/a/x.md", "#");
        assert fs.ls("/").equals(List.of("a")) && fs.ls("/a").equals(List.of("b", "x.md")) && fs.ls("/a/b/c/notes.txt").equals(List.of("notes.txt"));
        assert fs.read("/a/b/c/notes.txt").equals("hello world") && fs.size("/a") == 12 && fs.size("/") == 12;
        assert fs.find(".txt").equals(List.of("/a/b/c/notes.txt"));
        try { fs.mkdir("/a/x.md/y"); assert false; } catch (IllegalStateException ok) {}
        assert fs.delete("/a/b") && fs.size("/") == 1 && fs.find(".txt").isEmpty();
        System.out.println("L05 file system (Composite): all checks passed");
    }
}
