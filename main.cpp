#include <bits/stdc++.h>
using namespace std;

template <class Key, class Compare = std::less<Key>>
class ESet {
    struct Node {
        Key key;
        uint32_t prio;
        int sz;
        int ref;
        Node *l, *r;
        Node(const Key &k, uint32_t p): key(k), prio(p), sz(1), ref(1), l(nullptr), r(nullptr) {}
    };

    Node *root = nullptr;
    Compare comp;

    static int getsz(Node *u){ return u? u->sz : 0; }
    static void pull(Node *u){ if(u) u->sz = 1 + getsz(u->l) + getsz(u->r); }

    static void addref(Node *u){ if(u) ++u->ref; }
    static void release(Node *u){ if(!u) return; if(--u->ref==0){ release(u->l); release(u->r); delete u; } }

    static uint32_t rng(){ static uint64_t x=88172645463393265ull; x ^= x<<7; x ^= x>>9; x ^= x<<8; return (uint32_t)(x & 0xffffffffu); }

    Node* make_from(Node *base, Node *L, Node *R){ Node *v = new Node(base->key, base->prio); v->l=L; v->r=R; addref(L); addref(R); pull(v); return v; }

    pair<Node*, Node*> splitLess(Node *u, const Key &k){
        if(!u) return {nullptr,nullptr};
        if(comp(u->key, k)){
            auto pr = splitLess(u->r, k);
            Node *left = make_from(u, u->l, pr.first);
            return {left, pr.second};
        } else {
            auto pr = splitLess(u->l, k);
            Node *right = make_from(u, pr.second, u->r);
            return {pr.first, right};
        }
    }

    pair<Node*, Node*> splitLE(Node *u, const Key &k){
        if(!u) return {nullptr,nullptr};
        if(!comp(k, u->key)){
            auto pr = splitLE(u->r, k);
            Node *left = make_from(u, u->l, pr.first);
            return {left, pr.second};
        } else {
            auto pr = splitLE(u->l, k);
            Node *right = make_from(u, pr.second, u->r);
            return {pr.first, right};
        }
    }

    Node* merge(Node *a, Node *b){
        if(!a){ if(b) addref(b); return b; }
        if(!b){ addref(a); return a; }
        if(a->prio > b->prio){
            Node *nr = new Node(a->key, a->prio);
            nr->l = a->l; addref(nr->l);
            nr->r = merge(a->r, b);
            pull(nr); return nr;
        } else {
            Node *nr = new Node(b->key, b->prio);
            nr->r = b->r; addref(nr->r);
            nr->l = merge(a, b->l);
            pull(nr); return nr;
        }
    }

    Node* findNode(Node *u, const Key &k) const {
        while(u){
            if(comp(k, u->key)) u = u->l;
            else if(comp(u->key, k)) u = u->r;
            else return u;
        }
        return nullptr;
    }

    Node* lower_bound_node(const Key &k) const {
        Node *u = root, *ans = nullptr;
        while(u){
            if(!comp(u->key, k)) { ans=u; u=u->l; }
            else u=u->r;
        }
        return ans;
    }

    Node* upper_bound_node(const Key &k) const {
        Node *u = root, *ans = nullptr;
        while(u){
            if(comp(k, u->key)) { ans=u; u=u->l; }
            else u=u->r;
        }
        return ans;
    }

    Node* minNode(Node *u) const { if(!u) return nullptr; while(u->l) u=u->l; return u; }

    size_t count_leq(const Key &x) const {
        size_t res=0; Node *u=root;
        while(u){
            if(comp(u->key, x)){
                res += (size_t)getsz(u->l) + 1; u = u->r;
            } else if(comp(x, u->key)){
                u = u->l;
            } else {
                res += (size_t)getsz(u->l) + 1; break;
            }
        }
        return res;
    }

    size_t count_lt(const Key &x) const { size_t res=0; Node *u=root; while(u){ if(comp(u->key, x)){ res += (size_t)getsz(u->l)+1; u=u->r; } else u=u->l; } return res; }

public:
    class iterator{
        friend class ESet;
        const ESet *owner=nullptr; Key cur{}; bool is_end=true;
        iterator(const ESet *o, Node *p){ owner=o; if(p){ cur=p->key; is_end=false; } }
        iterator(const ESet *o, const Key &k, bool endf){ owner=o; cur=k; is_end=endf; }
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
        bool operator!=(const iterator &other) const { return !(*this==other); }
        iterator& operator++(){ if(!owner || is_end) return *this; Node *nxt = owner->upper_bound_node(cur); if(!nxt) is_end=true; else cur=nxt->key; return *this; }
        iterator& operator--(){ if(!owner || is_end) return *this; Node *beg = owner->minNode(owner->root); if(!beg) { is_end=true; return *this; } if(!owner->comp(beg->key, cur) && !owner->comp(cur, beg->key)) return *this; Node *u=owner->root, *ans=nullptr; while(u){ if(owner->comp(u->key, cur)){ ans=u; u=u->r; } else u=u->l; } if(ans) cur=ans->key; return *this; }
    };

    ESet() = default;
    ~ESet(){ release(root); root=nullptr; }
    ESet(const ESet &other){ root=other.root; addref(root); }
    ESet& operator=(const ESet &other){ if(this==&other) return *this; release(root); root=other.root; addref(root); return *this; }
    ESet(ESet &&other) noexcept { root=other.root; other.root=nullptr; }
    ESet& operator=(ESet &&other) noexcept { if(this==&other) return *this; release(root); root=other.root; other.root=nullptr; return *this; }

    pair<iterator,bool> emplace(const Key &k){ if(findNode(root,k)) return { iterator(this, findNode(root,k)), false }; auto pr1 = splitLess(root, k); Node *mid = new Node(k, rng()); auto left = merge(pr1.first, mid); auto newroot = merge(left, pr1.second); release(root); root = newroot; return { iterator(this, findNode(root,k)), true }; }
    size_t erase(const Key &k){ if(!findNode(root,k)) return 0; auto pr1 = splitLess(root, k); auto pr2 = splitLE(pr1.second, k); release(pr2.first); Node *newroot = merge(pr1.first, pr2.second); release(root); root = newroot; return 1; }

    iterator find(const Key &k) const { return iterator(this, findNode(root,k)); }
    size_t size() const noexcept { return getsz(root); }
    size_t range_inclusive(const Key &l, const Key &r) const { if(comp(r,l)) return 0; return count_leq(r) - count_lt(l); }

    iterator lower_bound(const Key &k) const { return iterator(this, lower_bound_node(k)); }
    iterator upper_bound(const Key &k) const { return iterator(this, upper_bound_node(k)); }
    iterator begin() const noexcept { return iterator(this, minNode(root)); }
    iterator end() const noexcept { return iterator(this, Key{}, true); }
};

int main(){
    vector< unique_ptr<ESet<long long>> > s;
    s.emplace_back(make_unique<ESet<long long>>());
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
                        try { long long val = *it; if(val==b) valid=false; } catch(...) {}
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
                    auto it2 = it; auto it2dec = it2; --it2dec; if (it == it2dec) valid = false;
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
                    ++it; auto it2 = it; ++it2; if (it == it2) valid = false; else { try{ printf("%lld\n", *it); } catch(...){ printf("-1\n"); } }
                }
                if (!valid) printf("-1\n");
                break;
            }
        }
    }
    return 0;
}
