#include <bits/stdc++.h>
using namespace std;

template <class Key, class Compare = std::less<Key>>
class ESet {
    struct Node {
        Key key;
        uint32_t prio;
        int sz;
        Node *l, *r;
        Node(const Key &k, uint32_t p) : key(k), prio(p), sz(1), l(nullptr), r(nullptr) {}
    };

    Node *root = nullptr;
    size_t n = 0;
    Compare comp;

    static int getsz(Node *u){ return u? u->sz : 0; }
    static void pull(Node *u){ if(u) u->sz = 1 + getsz(u->l) + getsz(u->r); }

    static uint32_t rng(){
        static uint64_t x=88172645463393265ull;
        x ^= x<<7; x ^= x>>9; x ^= x<<8; return (uint32_t)(x & 0xffffffffu);
    }

    Node* rotateRight(Node *y){ Node *x=y->l; y->l=x->r; x->r=y; pull(y); pull(x); return x; }
    Node* rotateLeft(Node *x){ Node *y=x->r; x->r=y->l; y->l=x; pull(x); pull(y); return y; }

    Node* insertRec(Node *u, const Key &k, bool &ins){
        if(!u){ ins=true; ++n; return new Node(k, rng()); }
        if(comp(k, u->key)){
            u->l = insertRec(u->l, k, ins);
            if(u->l && u->l->prio > u->prio) u = rotateRight(u);
        } else if(comp(u->key, k)){
            u->r = insertRec(u->r, k, ins);
            if(u->r && u->r->prio > u->prio) u = rotateLeft(u);
        } else {
            ins=false; // exists
        }
        pull(u); return u;
    }

    Node* eraseRec(Node *u, const Key &k, bool &erased){
        if(!u) return u;
        if(comp(k, u->key)) u->l = eraseRec(u->l, k, erased);
        else if(comp(u->key, k)) u->r = eraseRec(u->r, k, erased);
        else{
            erased=true; --n;
            Node *ret = nullptr;
            if(!u->l) ret = u->r;
            else if(!u->r) ret = u->l;
            else{
                if(u->l->prio > u->r->prio){ u = rotateRight(u); u->r = eraseRec(u->r, k, erased); ret=u; }
                else { u = rotateLeft(u); u->l = eraseRec(u->l, k, erased); ret=u; }
                pull(ret); return ret;
            }
            delete u; return ret;
        }
        pull(u); return u;
    }

    static void destroyTree(Node *u){ if(!u) return; destroyTree(u->l); destroyTree(u->r); delete u; }
    static Node* cloneTree(Node *u){ if(!u) return nullptr; Node *v = new Node(u->key, u->prio); v->l = cloneTree(u->l); v->r = cloneTree(u->r); pull(v); return v; }

    // count of keys <= x
    size_t count_leq(const Key &x) const {
        size_t res = 0; Node *u = root;
        while(u){
            if(comp(u->key, x)){
                res += (size_t)getsz(u->l) + 1;
                u = u->r;
            } else if(comp(x, u->key)){
                u = u->l;
            } else { // equal
                res += (size_t)getsz(u->l) + 1; break;
            }
        }
        return res;
    }

    Node* minNode(Node *u) const { if(!u) return nullptr; while(u->l) u = u->l; return u; }

    Node* lower_bound_node(const Key &k) const {
        Node *u = root, *ans = nullptr;
        while(u){
            if(!comp(u->key, k)) { ans = u; u = u->l; }
            else u = u->r;
        }
        return ans;
    }

    Node* upper_bound_node(const Key &k) const {
        Node *u = root, *ans = nullptr;
        while(u){
            if(comp(k, u->key)) { ans = u; u = u->l; }
            else u = u->r;
        }
        return ans;
    }

public:
    class iterator {
        friend class ESet;
        const ESet *owner = nullptr;
        Key cur{};
        bool is_end = true;
        iterator(const ESet *o, Node *p){ owner=o; if(p){ cur=p->key; is_end=false; } }
        iterator(const ESet *o, const Key &k, bool end_flag){ owner=o; cur=k; is_end=end_flag; }
    public:
        iterator() = default;
        const Key &operator*() const {
            if(is_end || !owner) throw std::out_of_range("dereference end");
            Node *u = owner->findNode(owner->root, cur);
            if(!u) throw std::out_of_range("invalid iterator");
            return u->key;
        }
        bool operator==(const iterator &other) const {
            if(owner!=other.owner) return false;
            if(is_end && other.is_end) return true;
            if(is_end!=other.is_end) return false;
            return !owner->comp(cur, other.cur) && !owner->comp(other.cur, cur);
        }
        bool operator!=(const iterator &other) const { return !(*this == other); }
        iterator& operator++(){
            if(!owner || is_end) return *this;
            Node *nxt = owner->upper_bound_node(cur);
            if(!nxt) { is_end=true; }
            else { cur = nxt->key; }
            return *this;
        }
        iterator& operator--(){
            if(!owner || is_end) return *this;
            Node *beg = owner->minNode(owner->root);
            if(!beg) { is_end=true; return *this; }
            // if already at begin, do nothing
            if(!owner->comp(beg->key, cur) && !owner->comp(cur, beg->key)) return *this;
            Node *u = owner->root, *ans = nullptr;
            while(u){
                if(owner->comp(u->key, cur)) { ans = u; u = u->r; }
                else u = u->l;
            }
            if(ans) cur = ans->key; // else stay
            return *this;
        }
    };

    ESet() = default;
    ~ESet(){ clear(); }
    void clear(){ destroyTree(root); root=nullptr; n=0; }

    ESet(const ESet &other){ root = cloneTree(other.root); n = other.n; }
    ESet& operator=(const ESet &other){ if(this==&other) return *this; clear(); root = cloneTree(other.root); n = other.n; return *this; }
    ESet(ESet &&other) noexcept { root = other.root; n = other.n; other.root=nullptr; other.n=0; }
    ESet& operator=(ESet &&other) noexcept { if(this==&other) return *this; clear(); root = other.root; n = other.n; other.root=nullptr; other.n=0; return *this; }

    pair<iterator,bool> emplace(const Key &k){ bool ins=false; Node *before = findNode(root, k); if(before){ return { iterator(this, before), false }; } root = insertRec(root, k, ins); return { iterator(this, findNode(root, k)), ins }; }
    size_t erase(const Key &k){ bool erased=false; if(findNode(root,k)==nullptr) return 0; root = eraseRec(root, k, erased); return erased?1:0; }
    typename ESet::Node* findNode(Node *u, const Key &k) const { while(u){ if(comp(k,u->key)) u=u->l; else if(comp(u->key,k)) u=u->r; else return u;} return nullptr; }
    iterator find(const Key &k) const { Node *u = findNode(root, k); return iterator(this, u); }
    size_t size() const noexcept { return n; }

    size_t range_inclusive(const Key &l, const Key &r) const { if(comp(r,l)) return 0; return count_leq(r) - count_lt(l); }

    iterator lower_bound(const Key &k) const { return iterator(this, lower_bound_node(k)); }
    iterator upper_bound(const Key &k) const { return iterator(this, upper_bound_node(k)); }
    iterator begin() const noexcept { return iterator(this, minNode(root)); }
    iterator end() const noexcept { return iterator(this, Key{}, true); }

private:
    size_t count_lt(const Key &x) const { // count strictly < x
        size_t res=0; Node *u=root;
        while(u){
            if(comp(u->key, x)) { res += (size_t)getsz(u->l) + 1; u = u->r; }
            else u = u->l;
        }
        return res;
    }
};

int main(){

    vector< unique_ptr<ESet<long long>> > s;
    s.emplace_back(make_unique<ESet<long long>>()); // s[0]
    ESet<long long>::iterator it; bool valid=false; long long it_a=-1; int lst=0;

    int op;
    while ( scanf("%d", &op) == 1 ){
        long long a,b,c;
        switch(op){
            case 0: {
                scanf("%lld%lld", &a, &b);
                while ((size_t)a >= s.size()) s.emplace_back(make_unique<ESet<long long>>());
                auto p = s[a]->emplace(b);
                if(p.second){ it = p.first; it_a = a; valid = true; }
                break;
            }
            case 1: {
                scanf("%lld%lld", &a, &b);
                while ((size_t)a >= s.size()) s.emplace_back(make_unique<ESet<long long>>());
                if (valid && it_a==a){
                    if(it != s[a]->end()){
                        const long long *pv = nullptr;
                        // safe deref without exceptions
                        ESet<long long>::iterator tmp = it;
                        // emulate deref by finding key equal to current iterator's key
                        // we rely on operator* to not throw by checking end above
                        try {
                            long long val = *tmp;
                            if(val==b) valid=false;
                        } catch(...) {}
                    }
                }
                s[a]->erase(b);
                break;
            }
            case 2: {
                scanf("%lld", &a);
                while ((size_t)a >= s.size()) s.emplace_back(make_unique<ESet<long long>>());
                s.emplace_back(make_unique<ESet<long long>>(*s[a]));
                ++lst;
                break;
            }
            case 3: {
                scanf("%lld%lld", &a, &b);
                while ((size_t)a >= s.size()) s.emplace_back(make_unique<ESet<long long>>());
                auto it2 = s[a]->find(b);
                if(it2 != s[a]->end()){
                    printf("true\n");
                    it = it2; it_a = a; valid = true;
                } else {
                    printf("false\n");
                }
                break;
            }
            case 4: {
                scanf("%lld%lld%lld", &a, &b, &c);
                while ((size_t)a >= s.size()) s.emplace_back(make_unique<ESet<long long>>());
                size_t cnt = s[a]->range_inclusive(b,c);
                printf("%zu\n", cnt);
                break;
            }
            case 5: {
                if (valid){
                    auto it2 = it;
                    auto it2dec = it2; --it2dec;
                    if (it == it2dec) valid = false;
                }
                if (valid){
                    --it;
                    try{ printf("%lld\n", *it); }
                    catch(...){ printf("-1\n"); }
                } else {
                    printf("-1\n");
                }
                break;
            }
            case 6: {
                if (valid){
                    ++it;
                    auto it2 = it; ++it2;
                    if (it == it2) valid = false; else {
                        try{ printf("%lld\n", *it); }
                        catch(...){ printf("-1\n"); }
                    }
                }
                if (!valid) printf("-1\n");
                break;
            }
        }
    }
    return 0;
}
